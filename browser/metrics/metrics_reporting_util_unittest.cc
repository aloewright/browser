/* Copyright (c) 2021 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <memory>

#include "brave/browser/metrics/buildflags/buildflags.h"
#include "brave/browser/metrics/metrics_reporting_util.h"
#include "build/build_config.h"
#include "chrome/test/base/testing_browser_process.h"
#include "components/metrics/metrics_pref_names.h"
#include "components/prefs/pref_service.h"
#include "testing/gtest/include/gtest/gtest.h"

#if BUILDFLAG(IS_MAC) && defined(OFFICIAL_BUILD) && \
    defined(BRAVE_DEBLOATED_BUILD) && !defined(KO_BUILD)
#include "components/crash/core/app/crash_reporter_client.h"

TEST(MetricsUtilTest, DebloatedCrashUploadUrlIsEmpty) {
  crash_reporter::CrashReporterClient client;
  EXPECT_TRUE(client.GetUploadUrl().empty());
}
#endif

TEST(MetricsUtilTest, CrashReportPermissionAskDialogTest) {
#if BUILDFLAG(ENABLE_CRASH_DIALOG)
  g_browser_process->local_state()->SetBoolean(
      metrics::prefs::kMetricsReportingEnabled, false);
  EXPECT_TRUE(ShouldShowCrashReportPermissionAskDialog());

  g_browser_process->local_state()->SetBoolean(
      metrics::prefs::kMetricsReportingEnabled, true);
  EXPECT_FALSE(ShouldShowCrashReportPermissionAskDialog());
#else
  EXPECT_FALSE(ShouldShowCrashReportPermissionAskDialog());
#endif
}
