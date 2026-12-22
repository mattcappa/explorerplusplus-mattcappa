// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "BrowserCommands.h"
#include "BrowserWindow.h"
#include "BrowserWindowFactory.h"
#include "RebarBandStorageData.h"
#include "WindowStorage.h"
#include <boost/algorithm/string/trim.hpp>
#include <algorithm>
#include <cwctype>

namespace BrowserCommands
{

void NewWindow(BrowserWindow *browser, BrowserWindowFactory *browserFactory,
	const std::vector<TabStorageData> &tabs)
{
	auto initialData = browser->GetStorageData();
	initialData.tabs = tabs;
	initialData.selectedTab = 0;

	constexpr int windowOffsetInPixels = 10;
	OffsetRect(&initialData.bounds, windowOffsetInPixels, windowOffsetInPixels);

	browserFactory->CreateBrowserWindow(initialData);
}

std::optional<std::wstring> BuildRemoteComputerPath(const std::wstring &hostname)
{
	auto host = boost::algorithm::trim_copy(hostname);
	if (host.starts_with(L"\\\\"))
	{
		host.erase(0, 2);
	}

	if (host.empty() || host.size() > 255 || host == L"." || host == L".."
		|| host.find_first_of(L"\\/:*?\"<>|") != std::wstring::npos
		|| std::ranges::any_of(host, [](wchar_t ch) { return iswspace(ch) || iswcntrl(ch); }))
	{
		return std::nullopt;
	}

	return L"\\\\" + host + L"\\C$";
}

}
