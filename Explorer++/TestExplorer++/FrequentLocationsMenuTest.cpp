// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "FrequentLocationsMenu.h"
#include "BrowserTestBase.h"
#include "BrowserWindowFake.h"
#include "MainResource.h"
#include "MenuViewTestApi.h"
#include "MenuViewTestHelper.h"
#include "PidlTestHelper.h"
#include "RootMenuViewTestApi.h"
#include "ShellBrowser/ShellBrowser.h"
#include "ShellBrowser/ShellNavigationController.h"
#include "ShellIconLoaderFake.h"
#include "TestMenuView.h"
#include <gtest/gtest.h>

class FrequentLocationsMenuTest : public BrowserTestBase
{
protected:
	FrequentLocationsMenuTest() :
		m_browser(AddBrowser()),
		m_menu(&m_menuView, &m_acceleratorManager, &m_frequentLocationsModel, m_browser,
			&m_shellIconLoader)
	{
	}

	ShellIconLoaderFake m_shellIconLoader;

	BrowserWindowFake *const m_browser;

	TestMenuView m_menuView;
	FrequentLocationsMenu m_menu;
};

TEST_F(FrequentLocationsMenuTest, CheckItems)
{
	std::wstring path1 = L"c:\\fake1";
	m_browser->AddTab(path1);
	m_browser->AddTab(path1);

	std::wstring path2 = L"c:\\fake2";
	m_browser->AddTab(path2);

	std::wstring path3 = L"c:\\fake3";
	m_browser->AddTab(path3);
	m_browser->AddTab(path3);
	m_browser->AddTab(path3);

	MenuViewTestHelper::CheckShellItemDetails(&m_menuView,
		{ CreateSimplePidlForTest(path3), CreateSimplePidlForTest(path1),
			CreateSimplePidlForTest(path2) });
}

TEST_F(FrequentLocationsMenuTest, RecentRemoteMenuExcludesLocalLocations)
{
	TestMenuView menuView;
	RecentRemoteLocationsMenu menu(&menuView, &m_acceleratorManager, &m_frequentLocationsModel,
		m_browser, &m_resourceLoader);
	m_browser->AddTab(L"c:\\fake");

	MenuViewTestApi::OnPopupWillShowForDpi(&menuView, 96);
	ASSERT_EQ(menuView.GetNumItems(), 1);
	auto id = MenuViewTestApi::GetItemId(&menuView, 0);
	EXPECT_EQ(MenuViewTestApi::GetItemFullText(&menuView, id),
		m_resourceLoader.LoadString(IDS_GO_NO_RECENT_REMOTE_PCS));
	EXPECT_FALSE(MenuViewTestApi::IsItemEnabled(&menuView, id));
	MenuViewTestApi::OnPopupClosed(&menuView);
}

TEST_F(FrequentLocationsMenuTest, RecentRemoteMenuShowsAndOpensLastFolder)
{
	auto *tab = m_browser->AddTab(L"C:\\");
	auto remote = CreateSimplePidlForTest(L"\\\\localhost\\RecentRemoteTest");
	m_frequentLocationsModel.RegisterLocationVisit(remote);

	TestMenuView menuView;
	RecentRemoteLocationsMenu menu(&menuView, &m_acceleratorManager, &m_frequentLocationsModel,
		m_browser, &m_resourceLoader);
	MenuViewTestApi::OnPopupWillShowForDpi(&menuView, 96);
	ASSERT_EQ(menuView.GetNumItems(), 1);
	auto id = MenuViewTestApi::GetItemId(&menuView, 0);
	EXPECT_THAT(MenuViewTestApi::GetItemFullText(&menuView, id),
		testing::StartsWith(L"localhost - "));
	EXPECT_TRUE(MenuViewTestApi::IsItemEnabled(&menuView, id));

	RootMenuViewTestApi::SelectItemAtIndex(&menuView, 0, false, false);
	auto *navigationController = tab->GetShellBrowser()->GetNavigationController();
	EXPECT_EQ(navigationController->GetCurrentEntry()->GetPidl(), remote);
	MenuViewTestApi::OnPopupClosed(&menuView);
}
