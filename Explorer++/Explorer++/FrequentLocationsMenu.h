// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#pragma once

#include "ShellItemsMenu.h"
#include <boost/signals2.hpp>
#include <vector>

class FrequentLocationsModel;
class ResourceLoader;

class FrequentLocationsMenu : public ShellItemsMenu
{
public:
	FrequentLocationsMenu(MenuView *menuView, const AcceleratorManager *acceleratorManager,
		FrequentLocationsModel *frequentLocationsModel, BrowserWindow *browserWindow,
		ShellIconLoader *shellIconLoader);

private:
	static constexpr int MAX_MENU_ITEMS = 10;

	void OnLocationsChanged();
	static std::vector<PidlAbsolute> GetLocations(
		const FrequentLocationsModel *frequentLocationsModel);

	FrequentLocationsModel *const m_frequentLocationsModel;
	std::vector<boost::signals2::scoped_connection> m_connections;
};

class RecentRemoteLocationsMenu : public MenuBase
{
public:
	RecentRemoteLocationsMenu(MenuView *menuView, const AcceleratorManager *acceleratorManager,
		FrequentLocationsModel *model, BrowserWindow *browser,
		const ResourceLoader *resourceLoader);

private:
	void RebuildMenu();

	FrequentLocationsModel *const m_model;
	BrowserWindow *const m_browser;
	const ResourceLoader *const m_resourceLoader;
	boost::signals2::scoped_connection m_connection;
	boost::signals2::scoped_connection m_popupConnection;
	bool m_dirty = true;
};
