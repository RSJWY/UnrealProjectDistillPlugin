// Fill out your copyright notice in the Description page of Project Settings.

#include "Utility/CommonUtility.h"
#include "ALS_Macro.h"

#include "ProjectDistillPlugins.h"

#include "HAL/PlatformMisc.h"
#include "IImageWrapper.h"
#include "IImageWrapperModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "RenderingThread.h"
#include "TextureResource.h"

// OpenSSL 只用于硬件特征码的 SHA-256 摘要，不参与任何授权校验。
#define UI UI_ST
THIRD_PARTY_INCLUDES_START
#include "openssl/sha.h"
THIRD_PARTY_INCLUDES_END
#undef UI

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include "Windows/AllowWindowsPlatformAtomics.h"
#include <windows.h>
#include <comdef.h>
#include <Wbemidl.h>
#include "Windows/HideWindowsPlatformAtomics.h"
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
	/** 去除硬件查询结果首尾空白，与旧的 WMIC 输出清理方式保持一致。 */
	void NormalizeHardwareString(FString& Value)
	{
		Value.TrimStartAndEndInline();

		FString Cleaned;
		Cleaned.Reserve(Value.Len());
		for (const TCHAR Character : Value)
		{
			if (!FChar::IsWhitespace(Character))
			{
				Cleaned.AppendChar(Character);
			}
		}
		Value = MoveTemp(Cleaned);
	}

#if PLATFORM_WINDOWS
	/**
	 * 通过 WMI 读取单个字符串属性。
	 *
	 * wmic.exe 已从新版 Windows 中移除，因此这里直接使用 WMI COM 接口查询
	 * Win32_BIOS / Win32_BaseBoard，避免依赖外部命令行程序。
	 */
	FString QueryWmiProperty(const TCHAR* Query, const TCHAR* PropertyName)
	{
		FString Result;

		const HRESULT InitResult = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		const bool bShouldUninitialize = SUCCEEDED(InitResult);
		if (FAILED(InitResult) && InitResult != RPC_E_CHANGED_MODE)
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] COM initialization failed: 0x%08X"), static_cast<uint32>(InitResult)));
			return Result;
		}

		IWbemLocator* Locator = nullptr;
		IWbemServices* Services = nullptr;
		IEnumWbemClassObject* Enumerator = nullptr;
		IWbemClassObject* Object = nullptr;
		BSTR Namespace = nullptr;
		BSTR Language = nullptr;
		BSTR QueryText = nullptr;

		auto Cleanup = [&]()
		{
			if (Object != nullptr)
			{
				Object->Release();
			}
			if (Enumerator != nullptr)
			{
				Enumerator->Release();
			}
			if (Services != nullptr)
			{
				Services->Release();
			}
			if (Locator != nullptr)
			{
				Locator->Release();
			}
			if (QueryText != nullptr)
			{
				::SysFreeString(QueryText);
			}
			if (Language != nullptr)
			{
				::SysFreeString(Language);
			}
			if (Namespace != nullptr)
			{
				::SysFreeString(Namespace);
			}
			if (bShouldUninitialize)
			{
				::CoUninitialize();
			}
		};

		do
		{
			HRESULT Hr = ::CoCreateInstance(
				CLSID_WbemLocator,
				nullptr,
				CLSCTX_INPROC_SERVER,
				IID_IWbemLocator,
				reinterpret_cast<LPVOID*>(&Locator));
			if (FAILED(Hr))
			{
				JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] Create WMI locator failed: 0x%08X"), static_cast<uint32>(Hr)));
				break;
			}

			Namespace = ::SysAllocString(L"ROOT\\CIMV2");
			Hr = Locator->ConnectServer(
				Namespace,
				nullptr,
				nullptr,
				nullptr,
				0,
				nullptr,
				nullptr,
				&Services);
			if (FAILED(Hr))
			{
				JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] Connect WMI namespace failed: 0x%08X"), static_cast<uint32>(Hr)));
				break;
			}

			Hr = ::CoSetProxyBlanket(
				Services,
				RPC_C_AUTHN_WINNT,
				RPC_C_AUTHZ_NONE,
				nullptr,
				RPC_C_AUTHN_LEVEL_CALL,
				RPC_C_IMP_LEVEL_IMPERSONATE,
				nullptr,
				EOAC_NONE);
			if (FAILED(Hr))
			{
				JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] Set WMI proxy security failed: 0x%08X"), static_cast<uint32>(Hr)));
				break;
			}

			Language = ::SysAllocString(L"WQL");
			QueryText = ::SysAllocString(Query);
			Hr = Services->ExecQuery(
				Language,
				QueryText,
				WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
				nullptr,
				&Enumerator);
			if (FAILED(Hr))
			{
				JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] WMI query failed: 0x%08X"), static_cast<uint32>(Hr)));
				break;
			}

			ULONG Returned = 0;
			Hr = Enumerator->Next(WBEM_INFINITE, 1, &Object, &Returned);
			if (FAILED(Hr))
			{
				JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] WMI enumeration failed: 0x%08X"), static_cast<uint32>(Hr)));
				break;
			}
			if (Returned == 0 || Object == nullptr)
			{
				break;
			}

			VARIANT Value;
			::VariantInit(&Value);
			Hr = Object->Get(PropertyName, 0, &Value, nullptr, nullptr);
			if (SUCCEEDED(Hr))
			{
				if (Value.vt == VT_BSTR && Value.bstrVal != nullptr)
				{
					Result = FString(Value.bstrVal);
				}
				else
				{
					JustLog(ELogSeverity::Warning, FString::Printf(TEXT("[CommonUtility] WMI property '%s' is empty or not a string (variant type %u)"), PropertyName, static_cast<uint32>(Value.vt)));
				}
			}
			else
			{
				JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] Read WMI property '%s' failed: 0x%08X"), PropertyName, static_cast<uint32>(Hr)));
			}
			::VariantClear(&Value);
		}
		while (false);

		Cleanup();
		NormalizeHardwareString(Result);
		return Result;
	}
#endif

	/** 把图片字节解码为 8-bit BGRA；失败时输出日志并返回 false。 */
	bool DecodeImageToBGRA(const TArray<uint8>& ImageData, int32& OutWidth, int32& OutHeight, TArray64<uint8>& OutRawData)
	{
		OutWidth = 0;
		OutHeight = 0;
		OutRawData.Reset();

		if (ImageData.IsEmpty())
		{
			JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Image data is empty")));
			return false;
		}

		IImageWrapperModule& ImageWrapperModule = FModuleManager::LoadModuleChecked<IImageWrapperModule>(FName("ImageWrapper"));
		const EImageFormat ImageFormat = ImageWrapperModule.DetectImageFormat(ImageData.GetData(), ImageData.Num());
		if (ImageFormat == EImageFormat::Invalid)
		{
			JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Unrecognized image format")));
			return false;
		}

		const TSharedPtr<IImageWrapper> ImageWrapper = ImageWrapperModule.CreateImageWrapper(ImageFormat);
		if (!ImageWrapper.IsValid())
		{
			JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Failed to create image wrapper")));
			return false;
		}

		if (!ImageWrapper->SetCompressed(ImageData.GetData(), ImageData.Num()))
		{
			JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Failed to set compressed image data")));
			return false;
		}

		OutWidth = ImageWrapper->GetWidth();
		OutHeight = ImageWrapper->GetHeight();
		if (OutWidth <= 0 || OutHeight <= 0)
		{
			JustLog(ELogSeverity::Error, FString::Printf(TEXT("[CommonUtility] Invalid image dimensions: %dx%d"), OutWidth, OutHeight));
			return false;
		}

		if (!ImageWrapper->GetRaw(ERGBFormat::BGRA, 8, OutRawData))
		{
			JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Failed to decode image to BGRA")));
			return false;
		}

		return true;
	}
}

bool UCommonUtility::IsEditorMode()
{
	return GEngine != nullptr && GEngine->IsEditor();
}

FString UCommonUtility::ReadText(FString Path)
{
	FString Data;
	const FString FullPath = FPaths::ConvertRelativePathToFull(FPaths::SourceConfigDir() + Path);
	if (!FFileHelper::LoadFileToString(Data, *FullPath))
	{
		JustLog(ELogSeverity::Warning, FString::Printf(TEXT("[CommonUtility] Failed to read text file: %s"), *FullPath));
		return FString();
	}
	return Data;
}

FString UCommonUtility::GetMacAddressInfo()
{
	const TArray<uint8> MacAddress = FPlatformMisc::GetMacAddress();
	if (MacAddress.Num() == 6)
	{
		FString MacStr;
		for (int32 Index = 0; Index < MacAddress.Num(); ++Index)
		{
			if (Index > 0)
			{
				MacStr += TEXT(":");
			}
			MacStr += FString::Printf(TEXT("%02X"), MacAddress[Index]);
		}
		return MacStr;
	}

	return TEXT("Failed to get MAC address");
}

FString UCommonUtility::GetBOISInfo()
{
#if PLATFORM_WINDOWS
	return QueryWmiProperty(TEXT("SELECT SerialNumber FROM Win32_BIOS"), TEXT("SerialNumber"));
#else
	return FString();
#endif
}

FString UCommonUtility::GetBaseBoardInfo()
{
#if PLATFORM_WINDOWS
	return QueryWmiProperty(TEXT("SELECT SerialNumber FROM Win32_BaseBoard"), TEXT("SerialNumber"));
#else
	return FString();
#endif
}

FString UCommonUtility::GetSystemMachineGuid()
{
	FString ResultGuid;
#if PLATFORM_WINDOWS
	if (!FPlatformMisc::QueryRegKey(
			HKEY_LOCAL_MACHINE,
			TEXT("SOFTWARE\\Microsoft\\Cryptography"),
			TEXT("MachineGuid"),
			ResultGuid)
		|| ResultGuid.IsEmpty())
	{
		ResultGuid = FPlatformMisc::GetDeviceId();
	}
#else
	ResultGuid = FPlatformMisc::GetDeviceId();
#endif

	if (ResultGuid.IsEmpty())
	{
		ResultGuid = TEXT("Unknown_Machine_Guid");
	}
	return ResultGuid;
}

FString UCommonUtility::GetMachineCode()
{
	// 以下拼接顺序和盐值必须保持不变，才能与旧版授权端使用的机器码一致。
	const FString MachineId = GetSystemMachineGuid();
	const FString CPUInfo = FString::FromInt(FPlatformMisc::NumberOfCores()) + FPlatformMisc::GetCPUBrand();

	FString DiskInfo = TEXT("GenericDisk");
#if PLATFORM_WINDOWS
	DWORD VolumeSerial = 0;
	::GetVolumeInformation(TEXT("C:\\"), nullptr, 0, &VolumeSerial, nullptr, nullptr, nullptr, 0);
	DiskInfo = FString::Printf(TEXT("%X"), static_cast<uint32>(VolumeSerial));
#endif

	const FString RawInfo = MachineId + CPUInfo + DiskInfo + TEXT("MySecretGameSalt_2024");
	const FTCHARToUTF8 Utf8RawInfo(*RawInfo);

	uint8 HashBytes[SHA256_DIGEST_LENGTH] = {};
	SHA256(
		reinterpret_cast<const unsigned char*>(Utf8RawInfo.Get()),
		static_cast<size_t>(Utf8RawInfo.Length()),
		HashBytes);

	const FString HashString = ::BytesToHex(HashBytes, SHA256_DIGEST_LENGTH);
	return HashString.Left(16).ToUpper();
}

FString UCommonUtility::BytesToStringUtf8(const TArray<uint8>& ByteArray, int32 Index, int32 Length)
{
	if (ByteArray.Num() <= 0)
	{
		return TEXT("");
	}

	if (Index < 0)
	{
		Length += Index;
		Index = 0;
	}
	if (Index >= ByteArray.Num())
	{
		return TEXT("");
	}
	if (Length > ByteArray.Num() - Index)
	{
		Length = ByteArray.Num() - Index;
	}
	if (Length <= 0)
	{
		return TEXT("");
	}

	FString String;
	const FUTF8ToTCHAR Source(reinterpret_cast<const ANSICHAR*>(ByteArray.GetData() + Index), Length);
	String.AppendChars(Source.Get(), Source.Length());
	return String;
}

TArray<uint8> UCommonUtility::StringToBytesUtf8(const FString& String)
{
	if (String.IsEmpty())
	{
		return TArray<uint8>();
	}

	const FTCHARToUTF8 Source(*String);
	TArray<uint8> ByteArray;
	ByteArray.Append(reinterpret_cast<const uint8*>(Source.Get()), Source.Length());
	return ByteArray;
}

FString UCommonUtility::BytesToHex(const TArray<uint8>& ByteArray, const bool AddSpaces, int32 Index, int32 Length)
{
	if (ByteArray.Num() <= 0)
	{
		return TEXT("");
	}

	if (Index < 0)
	{
		Length += Index;
		Index = 0;
	}
	if (Index >= ByteArray.Num())
	{
		return TEXT("");
	}
	if (Length > ByteArray.Num() - Index)
	{
		Length = ByteArray.Num() - Index;
	}
	if (Length <= 0)
	{
		return TEXT("");
	}

	const FString Hex = ::BytesToHex(ByteArray.GetData() + Index, Length);
	if (!AddSpaces)
	{
		return Hex;
	}

	FString String;
	String.Reserve((Hex.Len() / 2) * 3);
	for (int32 CharIndex = 1; CharIndex <= Hex.Len(); ++CharIndex)
	{
		String.AppendChar(Hex[CharIndex - 1]);
		if (((CharIndex % 2) == 0) && (CharIndex < Hex.Len()))
		{
			String.Append(TEXT(" "));
		}
	}
	return String;
}

TArray<uint8> UCommonUtility::HexToBytes(const FString& Hex)
{
	FString String = Hex.Replace(TEXT(" "), TEXT(""));
	if (String.IsEmpty())
	{
		return TArray<uint8>();
	}

	for (const TCHAR Character : String)
	{
		if (!::CheckTCharIsHex(Character))
		{
			return TArray<uint8>();
		}
	}

	TArray<uint8> ByteArray;
	ByteArray.SetNumZeroed((String.Len() + 1) / 2);
	const int32 ByteCount = ::HexToBytes(String, ByteArray.GetData());
	ByteArray.SetNum(ByteCount);
	return ByteArray;
}

int32 UCommonUtility::HexToInt(const FString& Hex)
{
	FString String = Hex.Replace(TEXT(" "), TEXT(""));
	String.TrimStartAndEndInline();
	if (String.IsEmpty())
	{
		return -1;
	}
	if (String.StartsWith(TEXT("0x"), ESearchCase::IgnoreCase))
	{
		String.RightChopInline(2);
		if (String.IsEmpty())
		{
			return -1;
		}
	}

	uint64 Value = 0;
	for (const TCHAR Character : String)
	{
		if (!::CheckTCharIsHex(Character))
		{
			return -1;
		}
		Value = (Value << 4) | static_cast<uint64>(::TCharToNibble(Character));
		if (Value > static_cast<uint64>(MAX_int32))
		{
			return -1;
		}
	}
	return static_cast<int32>(Value);
}

UTexture2DDynamic* UCommonUtility::CreateTextureFromBytes(const TArray<uint8>& ImageData)
{
	if (!IsInGameThread())
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] CreateTextureFromBytes must be called from the game thread")));
		return nullptr;
	}

	int32 Width = 0;
	int32 Height = 0;
	TArray64<uint8> RawData;
	if (!DecodeImageToBGRA(ImageData, Width, Height, RawData))
	{
		return nullptr;
	}

	UTexture2DDynamic* Texture = UTexture2DDynamic::Create(Width, Height);
	if (Texture == nullptr)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Failed to create dynamic texture")));
		return nullptr;
	}

	Texture->SRGB = true;
	Texture->UpdateResource();

	FTexture2DDynamicResource* TextureResource = static_cast<FTexture2DDynamicResource*>(Texture->GetResource());
	if (TextureResource != nullptr)
	{
		ENQUEUE_RENDER_COMMAND(WriteDynamicTextureFromBytes)(
			[TextureResource, RawData = MoveTemp(RawData)](FRHICommandListImmediate& RHICmdList) mutable
			{
				TextureResource->WriteRawToTexture_RenderThread(RawData);
			});
	}

	return Texture;
}

UTexture2D* UCommonUtility::ConvertBytesToTexture2D(const TArray<uint8>& ImageData)
{
	if (!IsInGameThread())
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] ConvertBytesToTexture2D must be called from the game thread")));
		return nullptr;
	}

	int32 Width = 0;
	int32 Height = 0;
	TArray64<uint8> RawData;
	if (!DecodeImageToBGRA(ImageData, Width, Height, RawData))
	{
		return nullptr;
	}

	UTexture2D* Texture = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
	if (Texture == nullptr)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Failed to create texture")));
		return nullptr;
	}

	Texture->SRGB = true;
	Texture->Filter = TextureFilter::TF_Bilinear;

	FTexturePlatformData* PlatformData = Texture->GetPlatformData();
	if (PlatformData == nullptr || PlatformData->Mips.Num() == 0)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("[CommonUtility] Texture has no platform mip data")));
		return nullptr;
	}

	void* TextureData = PlatformData->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
	FMemory::Memcpy(TextureData, RawData.GetData(), RawData.Num());
	PlatformData->Mips[0].BulkData.Unlock();
	Texture->UpdateResource();
	return Texture;
}
