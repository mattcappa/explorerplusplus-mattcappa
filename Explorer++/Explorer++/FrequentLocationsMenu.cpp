// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "stdafx.h"
#include "FrequentLocationsMenu.h"
#include "BrowserWindow.h"
#include "FrequentLocationsModel.h"
#include "MainResource.h"
#include "MenuView.h"
#include "NavigationHelper.h"
#include "ResourceLoader.h"
#include "../Helper/Helper.h"
#include "../Helper/ShellHelper.h"
#include <ctime>
#include <ranges>

FrequentLocationsMenu::FrequentLocationsMenu(MenuView *menuView,
	const AcceleratorManager *acceleratorManager, FrequentLocationsModel *frequentLocationsModel,
	BrowserWindow *browserWindow, ShellIconLoader *shellIconLoader) :
	ShellItemsMenu(menuView, acceleratorManager, GetLocations(frequentLocationsModel),
		browserWindow, shellIconLoader),
	m_frequentLocationsModel(frequentLocationsModel)
{
	m_connections.push_back(m_frequentLocationsModel->AddLocationsChangedObserver(
		std::bind_front(&FrequentLocationsMenu::OnLocationsChanged, this)));
}

void FrequentLocationsMenu::OnLocationsChanged()
{
	RebuildMenu(GetLocations(m_frequentLocationsModel));
}

std::vector<PidlAbsolute> FrequentLocationsMenu::GetLocations(
	const FrequentLocationsModel *frequentLocationsModel)
{
	std::vector<PidlAbsolute> pidls;

	for (const auto &visit : frequentLocationsModel->GetVisits() | std::views::take(MAX_MENU_ITEMS))
	{
		pidls.push_back(visit.GetLocation());
	}

	return pidls;
}

RecentRemoteLocationsMenu::RecentRemoteLocationsMenu(MenuView *menuView,
	const AcceleratorManager *acceleratorManager, FrequentLocationsModel *model,
	BrowserWindow *browser, const ResourceLoader *resourceLoader) :
	MenuBase(menuView, acceleratorManager),
	m_model(model),
	m_browser(browser),
	m_resourceLoader(resourceLoader),
	m_connection(model->AddLocationsChangedObserver([this] { m_dirty = true; })),
	m_popupConnection(menuView->AddPopupWillShowObserver(
		std::bind_front(&RecentRemoteLocationsMenu::RebuildMenu, this)))
{
	m_rootMenuView->AppendItem(
		MenuItemParams(m_resourceLoader->LoadString(IDS_GO_NO_RECENT_REMOTE_PCS))
			.SetEnabledCallback([] { return false; }));
}

void RecentRemoteLocationsMenu::RebuildMenu()
{
	if (!m_dirty)
	{
		return;
	}
	m_dirty = false;
	m_rootMenuView->ClearMenu();
	auto locations = m_model->GetRecentRemoteLocations();
	if (locations.empty())
	{
		m_rootMenuView->AppendItem(
			MenuItemParams(m_resourceLoader->LoadString(IDS_GO_NO_RECENT_REMOTE_PCS))
				.SetEnabledCallback([] { return false; }));
		return;
	}

	for (const auto &location : locations)
	{
		auto timestamp = SystemClock::Clock::to_time_t(location.visit.GetLastVisitTime());
		std::tm localTime = {};
		wchar_t formattedTime[512];
		std::wstring text = location.host;
		if (localtime_s(&localTime, &timestamp) == 0)
		{
			SYSTEMTIME systemTime = {};
			systemTime.wYear = static_cast<WORD>(localTime.tm_year + 1900);
			systemTime.wMonth = static_cast<WORD>(localTime.tm_mon + 1);
			systemTime.wDay = static_cast<WORD>(localTime.tm_mday);
			systemTime.wHour = static_cast<WORD>(localTime.tm_hour);
			systemTime.wMinute = static_cast<WORD>(localTime.tm_min);
			systemTime.wSecond = static_cast<WORD>(localTime.tm_sec);
			if (CreateSystemTimeString(&systemTime, formattedTime, std::size(formattedTime), FALSE))
			{
				text += L" - ";
				text += formattedTime;
			}
			else
			{
				LOG(WARNING) << "Couldn't format remote location visit time";
			}
		}
		else
		{
			LOG(WARNING) << "Couldn't convert remote location visit time";
		}

		auto pidl = location.visit.GetLocation();
		m_rootMenuView->AppendItem(MenuItemParams(text)
				.SetHelpText(GetFolderPathForDisplayWithFallback(pidl.Raw()))
				.SetSelectedCallback([this, pidl](bool ctrl, bool shift)
					{
						m_browser->OpenItem(
							pidl.Raw(), DetermineOpenDisposition(false, ctrl, shift));
					})
				.SetMiddleClickedCallback([this, pidl](bool ctrl, bool shift)
					{
						m_browser->OpenItem(
							pidl.Raw(), DetermineOpenDisposition(true, ctrl, shift));
					}));
	}
}
