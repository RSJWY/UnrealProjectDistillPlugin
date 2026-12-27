// Fill out your copyright notice in the Description page of Project Settings.

#include "Utility/NetworkUtility.h"

namespace
{
	bool IsAsciiLetterOrDigit(const TCHAR Character)
	{
		return (Character >= TEXT('a') && Character <= TEXT('z'))
			|| (Character >= TEXT('A') && Character <= TEXT('Z'))
			|| (Character >= TEXT('0') && Character <= TEXT('9'));
	}

	bool IsAsciiDigit(const TCHAR Character)
	{
		return Character >= TEXT('0') && Character <= TEXT('9');
	}

	bool IsValidPort(const FString& PortString)
	{
		if (PortString.IsEmpty() || PortString.Len() > 5)
		{
			return false;
		}

		int32 Port = 0;
		for (const TCHAR Character : PortString)
		{
			if (!IsAsciiDigit(Character))
			{
				return false;
			}
			Port = Port * 10 + (Character - TEXT('0'));
		}
		return Port >= 1 && Port <= 65535;
	}

	bool IsValidIPv4(const FString& Host)
	{
		TArray<FString> Octets;
		Host.ParseIntoArray(Octets, TEXT("."), false);
		if (Octets.Num() != 4)
		{
			return false;
		}

		for (const FString& Octet : Octets)
		{
			if (Octet.IsEmpty() || Octet.Len() > 3)
			{
				return false;
			}

			int32 Value = 0;
			for (const TCHAR Character : Octet)
			{
				if (!IsAsciiDigit(Character))
				{
					return false;
				}
				Value = Value * 10 + (Character - TEXT('0'));
			}
			if (Value > 255)
			{
				return false;
			}
		}
		return true;
	}

	bool IsValidIPv6Literal(const FString& Address)
	{
		if (Address.IsEmpty() || !Address.Contains(TEXT(":")))
		{
			return false;
		}

		FString LeftPart;
		FString RightPart;
		const int32 DoubleColonIndex = Address.Find(TEXT("::"), ESearchCase::CaseSensitive);
		const bool bCompressed = DoubleColonIndex != INDEX_NONE;
		if (bCompressed)
		{
			if (Address.Find(TEXT("::"), ESearchCase::CaseSensitive, ESearchDir::FromEnd) != DoubleColonIndex)
			{
				return false;
			}
			LeftPart = Address.Left(DoubleColonIndex);
			RightPart = Address.Mid(DoubleColonIndex + 2);
			if (LeftPart.EndsWith(TEXT(":")) || RightPart.StartsWith(TEXT(":")))
			{
				return false;
			}
		}
		else
		{
			LeftPart = Address;
		}

		auto CountGroups = [](const FString& Part, const bool bAllowIPv4Tail, int32& OutGroupCount) -> bool
		{
			OutGroupCount = 0;
			if (Part.IsEmpty())
			{
				return true;
			}

			TArray<FString> Groups;
			Part.ParseIntoArray(Groups, TEXT(":"), false);
			for (int32 Index = 0; Index < Groups.Num(); ++Index)
			{
				const FString& Group = Groups[Index];
				if (Group.IsEmpty())
				{
					return false;
				}

				if (Group.Contains(TEXT(".")))
				{
					if (!bAllowIPv4Tail || Index != Groups.Num() - 1 || !IsValidIPv4(Group))
					{
						return false;
					}
					OutGroupCount += 2;
					continue;
				}

				if (Group.Len() > 4)
				{
					return false;
				}
				for (const TCHAR Character : Group)
				{
					if (!::CheckTCharIsHex(Character))
					{
						return false;
					}
				}
				++OutGroupCount;
			}
			return true;
		};

		int32 LeftGroups = 0;
		int32 RightGroups = 0;
		// 点分 IPv4 只能出现在整个地址的最末尾。
		const bool bIPv4TailInLeft = !bCompressed;
		if (!CountGroups(LeftPart, bIPv4TailInLeft, LeftGroups)
			|| !CountGroups(RightPart, true, RightGroups))
		{
			return false;
		}

		const int32 TotalGroups = LeftGroups + RightGroups;
		return bCompressed ? TotalGroups < 8 : TotalGroups == 8;
	}

	bool IsValidHostName(const FString& Host)
	{
		if (Host.IsEmpty() || Host.Len() > 253)
		{
			return false;
		}

		// 全是数字和点的写法必须是合法的 IPv4，避免把 999.1.1.1 当域名放过。
		bool bLooksLikeIPv4 = true;
		for (const TCHAR Character : Host)
		{
			if (!IsAsciiDigit(Character) && Character != TEXT('.'))
			{
				bLooksLikeIPv4 = false;
				break;
			}
		}
		if (bLooksLikeIPv4)
		{
			return IsValidIPv4(Host);
		}

		TArray<FString> Labels;
		Host.ParseIntoArray(Labels, TEXT("."), false);
		if (Labels.Num() == 0)
		{
			return false;
		}

		for (const FString& Label : Labels)
		{
			if (Label.IsEmpty() || Label.Len() > 63 || Label.StartsWith(TEXT("-")) || Label.EndsWith(TEXT("-")))
			{
				return false;
			}
			for (const TCHAR Character : Label)
			{
				if (!IsAsciiLetterOrDigit(Character) && Character != TEXT('-'))
				{
					return false;
				}
			}
		}
		return true;
	}

	bool HasValidURLCharacters(const FString& URL)
	{
		for (const TCHAR Character : URL)
		{
			// 拒绝空白、控制字符和未编码的 URL 保留字符。
			if (Character <= 0x20 || Character == 0x7F)
			{
				return false;
			}
			switch (Character)
			{
			case TEXT('"'):
			case TEXT('<'):
			case TEXT('>'):
			case TEXT('\\'):
			case TEXT('^'):
			case TEXT('`'):
			case TEXT('{'):
			case TEXT('|'):
			case TEXT('}'):
				return false;
			default:
				break;
			}
		}
		return true;
	}
}

bool UNetworkUtility::IsValidWebURL(const FString& URL)
{
	if (URL.IsEmpty() || !HasValidURLCharacters(URL))
	{
		return false;
	}

	int32 SchemeLength = 0;
	if (URL.StartsWith(TEXT("http://"), ESearchCase::IgnoreCase))
	{
		SchemeLength = 7;
	}
	else if (URL.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase))
	{
		SchemeLength = 8;
	}
	else
	{
		return false;
	}

	const FString Remainder = URL.Mid(SchemeLength);
	if (Remainder.IsEmpty() || Remainder.StartsWith(TEXT("/")))
	{
		return false;
	}

	// 主机部分到第一个路径 / 查询 / 片段分隔符为止。
	int32 AuthorityEnd = INDEX_NONE;
	for (int32 Index = 0; Index < Remainder.Len(); ++Index)
	{
		const TCHAR Character = Remainder[Index];
		if (Character == TEXT('/') || Character == TEXT('?') || Character == TEXT('#'))
		{
			AuthorityEnd = Index;
			break;
		}
	}

	const FString Authority = AuthorityEnd == INDEX_NONE ? Remainder : Remainder.Left(AuthorityEnd);
	if (Authority.IsEmpty() || Authority.Contains(TEXT("@")))
	{
		return false;
	}

	if (Authority.StartsWith(TEXT("[")))
	{
		// IPv6 字面量：[address] 或 [address]:port
		const int32 ClosingBracket = Authority.Find(TEXT("]"), ESearchCase::CaseSensitive);
		if (ClosingBracket == INDEX_NONE || !IsValidIPv6Literal(Authority.Mid(1, ClosingBracket - 1)))
		{
			return false;
		}

		const FString PortPart = Authority.Mid(ClosingBracket + 1);
		if (!PortPart.IsEmpty())
		{
			if (!PortPart.StartsWith(TEXT(":")) || !IsValidPort(PortPart.Mid(1)))
			{
				return false;
			}
		}
		return true;
	}

	// 非 IPv6：主机名或 IPv4，可带 :port。未加方括号的 IPv6 不合法。
	FString Host = Authority;
	const int32 FirstColon = Authority.Find(TEXT(":"), ESearchCase::CaseSensitive);
	if (FirstColon != INDEX_NONE)
	{
		if (Authority.Find(TEXT(":"), ESearchCase::CaseSensitive, ESearchDir::FromEnd) != FirstColon)
		{
			return false;
		}
		Host = Authority.Left(FirstColon);
		if (!IsValidPort(Authority.Mid(FirstColon + 1)))
		{
			return false;
		}
	}

	return IsValidHostName(Host);
}
