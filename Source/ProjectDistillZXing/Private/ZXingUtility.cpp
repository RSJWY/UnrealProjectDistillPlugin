#include "ZXingUtility.h"
#include "ALS_Macro.h"

#include "Engine/Texture2D.h"

#include <exception>
#include <string>

THIRD_PARTY_INCLUDES_START
#include "ZXing/MultiFormatWriter.h"
#include "ZXing/BitMatrix.h"
#include "ZXing/CharacterSet.h"
THIRD_PARTY_INCLUDES_END

bool UZXingUtility::GenerateQRCode(FString Content, int32 Width, int32 Height, int32 Margin, UTexture2D*& OutTexture)
{
	OutTexture = nullptr;

	if (Content.IsEmpty() || Width <= 0 || Height <= 0)
	{
		JustLog(ELogSeverity::Error, FString(TEXT("GenerateQRCode: invalid content or size")));
		return false;
	}

	try
	{
		ZXing::MultiFormatWriter Writer(ZXing::BarcodeFormat::QRCode);
		Writer.setEncoding(ZXing::CharacterSet::UTF8);
		Writer.setMargin(Margin);

		std::string TextStr = TCHAR_TO_UTF8(*Content);
		auto Matrix = Writer.encode(TextStr, Width, Height);

		int32 RealWidth = Matrix.width();
		int32 RealHeight = Matrix.height();

		UTexture2D* NewTexture = UTexture2D::CreateTransient(RealWidth, RealHeight, PF_B8G8R8A8);
		if (!NewTexture)
		{
			return false;
		}

		FTexture2DMipMap& Mip = NewTexture->GetPlatformData()->Mips[0];
		void* Data = Mip.BulkData.Lock(LOCK_READ_WRITE);
		FColor* RawData = static_cast<FColor*>(Data);

		for (int32 y = 0; y < RealHeight; y++)
		{
			for (int32 x = 0; x < RealWidth; x++)
			{
				bool bIsBlack = Matrix.get(x, y);
				RawData[y * RealWidth + x] = bIsBlack ? FColor::Black : FColor::White;
			}
		}

		Mip.BulkData.Unlock();

		NewTexture->Filter = TextureFilter::TF_Nearest;
		NewTexture->SRGB = true;
		NewTexture->UpdateResource();

		OutTexture = NewTexture;
		return true;
	}
	catch (const std::exception& e)
	{
		JustLog(ELogSeverity::Error, FString::Printf(TEXT("ZXing Generation Error: %s"), UTF8_TO_TCHAR(e.what())));
		return false;
	}
}
