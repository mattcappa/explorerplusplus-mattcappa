// Copyright (C) Explorer++ Project
// SPDX-License-Identifier: GPL-3.0-only
// See LICENSE in the top level directory

#include "pch.h"
#include "FrequentLocationsStorageTestHelper.h"
#include "FrequentLocationsModel.h"
#include "FrequentLocationsStorageHelper.h"
#include "PidlTestHelper.h"

bool operator==(const FrequentLocationsModel &first, const FrequentLocationsModel &second)
{
	return first.GetVisits() == second.GetVisits();
}

namespace FrequentLocationsStorageTestHelper
{

void BuildReferenceModel(FrequentLocationsModel *frequentLocationsModel)
{
	using namespace std::chrono_literals;

	frequentLocationsModel->SetLocationVisits(
		{ BuildFrequentLocation(L"c:\\fake1", 20, SystemClock::TimePoint(1733488834758531us)),
			BuildFrequentLocation(L"c:\\fake2", 3, SystemClock::TimePoint(1732110119269690us)),
			BuildFrequentLocation(L"c:\\fake3", 65, SystemClock::TimePoint(1717940540499464us)) });
}

void BuildModelWithRecentRemoteLocation(FrequentLocationsModel *frequentLocationsModel)
{
	using namespace std::chrono_literals;

	std::vector<LocationVisitInfo> visits;
	for (int i = 0; i < FrequentLocationsStorageHelper::MAX_ITEMS_TO_STORE; ++i)
	{
		visits.push_back(BuildFrequentLocation(L"C:\\Fake" + std::to_wstring(i), 10,
			SystemClock::TimePoint(i * 1s)));
	}
	visits.push_back(BuildFrequentLocation(L"\\\\localhost\\RecentRemoteTest", 1,
		SystemClock::TimePoint(100s)));
	frequentLocationsModel->SetLocationVisits(visits);
}

LocationVisitInfo BuildFrequentLocation(const std::wstring &location, int numVisits,
	const SystemClock::TimePoint &lastVisitTime)
{
	return { CreateSimplePidlForTest(location), numVisits, lastVisitTime };
}

}
