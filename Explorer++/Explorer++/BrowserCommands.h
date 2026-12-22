// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "TabStorage.h"
#include <optional>
#include <string>
#include <vector>

class BrowserWindow;
class BrowserWindowFactory;

namespace BrowserCommands
{

void NewWindow(BrowserWindow *browser, BrowserWindowFactory *browserFactory,
	const std::vector<TabStorageData> &tabs = {});

std::optional<std::wstring> BuildRemoteComputerPath(const std::wstring &hostname);

}
