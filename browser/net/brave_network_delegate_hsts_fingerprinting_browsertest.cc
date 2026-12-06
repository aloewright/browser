/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include <map>
#include <optional>

#include "base/path_service.h"
#include "brave/components/constants/brave_paths.h"
#include "chrome/test/base/in_process_browser_test.h"
#include "chrome/test/base/ui_test_utils.h"
#include "content/public/browser/navigation_handle.h"
#include "content/public/browser/web_contents_observer.h"
#include "content/public/test/browser_test.h"
#include "content/public/test/browser_test_utils.h"
#include "content/public/test/content_mock_cert_verifier.h"
#include "net/dns/mock_host_resolver.h"
#include "net/http/http_response_headers.h"
#include "url/gurl.h"

using content::NavigationHandle;
using content::WebContents;
using content::WebContentsObserver;

class RedirectObserver : public WebContentsObserver {
 public:
  explicit RedirectObserver(WebContents* web_contents)
      : WebContentsObserver(web_contents) {}
  RedirectObserver(const RedirectObserver&) = delete;
  RedirectObserver& operator=(const RedirectObserver&) = delete;
  ~RedirectObserver() override = default;

  void DidFinishNavigation(NavigationHandle* handle) override {
    const net::HttpResponseHeaders* response = handle->GetResponseHeaders();
    if (response) {
      const bool has_sts_header =
          response->HasHeader("Strict-Transport-Security");
      sts_header_for_url_.insert(
          std::pair<GURL, bool>(handle->GetURL(), has_sts_header));
    }
  }

  std::optional<bool> has_sts_header(const GURL& url) const {
    auto iter = sts_header_for_url_.find(url);
    if (iter == sts_header_for_url_.end()) {
      return std::nullopt;
    }
    return iter->second;
  }

 private:
  std::map<GURL, bool> sts_header_for_url_;
};

class BraveNetworkDelegateBaseBrowserTest : public InProcessBrowserTest {
 public:
  void SetUpCommandLine(base::CommandLine* command_line) override {
    InProcessBrowserTest::SetUpCommandLine(command_line);
    mock_cert_verifier_.SetUpCommandLine(command_line);
  }

  void SetUpInProcessBrowserTestFixture() override {
    InProcessBrowserTest::SetUpInProcessBrowserTestFixture();
    mock_cert_verifier_.SetUpInProcessBrowserTestFixture();
  }

  void TearDownInProcessBrowserTestFixture() override {
    mock_cert_verifier_.TearDownInProcessBrowserTestFixture();
    InProcessBrowserTest::TearDownInProcessBrowserTestFixture();
  }

  void SetUpOnMainThread() override {
    InProcessBrowserTest::SetUpOnMainThread();
    mock_cert_verifier_.mock_cert_verifier()->set_default_result(net::OK);
    host_resolver()->AddRule("*", "127.0.0.1");

    base::FilePath test_data_dir;
    base::PathService::Get(brave::DIR_TEST_DATA, &test_data_dir);
    https_server_.ServeFilesFromDirectory(test_data_dir);
    content::SetupCrossSiteRedirector(&https_server_);
    ASSERT_TRUE(https_server_.Start());
  }

  content::WebContents* active_contents() {
    return browser()->tab_strip_model()->GetActiveWebContents();
  }

 protected:
  net::EmbeddedTestServer https_server_{net::EmbeddedTestServer::TYPE_HTTPS};

 private:
  content::ContentMockCertVerifier mock_cert_verifier_;
};

IN_PROC_BROWSER_TEST_F(BraveNetworkDelegateBaseBrowserTest, FirstPartySTS) {
  const GURL third_party = https_server_.GetURL("c.com", "/iframe_hsts.html");

  RedirectObserver redirect_observer(active_contents());
  ASSERT_TRUE(ui_test_utils::NavigateToURL(browser(), third_party));

  EXPECT_EQ(redirect_observer.has_sts_header(third_party), std::optional(true));
}

IN_PROC_BROWSER_TEST_F(BraveNetworkDelegateBaseBrowserTest, ThirdPartySTS) {
  const GURL third_party = https_server_.GetURL("c.com", "/iframe_hsts.html");
  const GURL first_party = https_server_.GetURL("a.com", "/hsts.html");

  RedirectObserver redirect_observer(active_contents());
  ASSERT_TRUE(ui_test_utils::NavigateToURL(browser(), first_party));

  EXPECT_EQ(redirect_observer.has_sts_header(third_party), std::optional(false));
}
