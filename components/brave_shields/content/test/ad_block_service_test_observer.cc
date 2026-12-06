// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#include "brave/components/brave_shields/content/test/ad_block_service_test_observer.h"

#include "base/functional/bind.h"
#include "base/memory/weak_ptr.h"
#include "brave/components/brave_shields/content/browser/ad_block_engine_wrapper.h"

namespace brave_shields {

namespace {

class AdBlockTestRuleWaiter : public AdBlockService::Observer {
 public:
  AdBlockTestRuleWaiter(AdBlockService* service,
                        const GURL& url,
                        const url::Origin& initiator,
                        blink::mojom::ResourceType resource_type)
      : url_(url), initiator_(initiator), resource_type_(resource_type) {
    observation_.Observe(service);
  }

  void Wait() {
    CheckRule();
    run_loop_.Run();
  }

 private:
  void OnFilterListLoaded(
      bool is_default_engine,
      AdBlockService::FilterListLoadResult result) override {
    if (result == AdBlockService::FilterListLoadResult::kLoaded) {
      CheckRule();
    }
  }

  void CheckRule() {
    observation_.GetSource()->AsyncCallAndReplyWithResult<bool>(
        base::BindOnce(
            [](const GURL& url, const url::Origin& initiator,
               blink::mojom::ResourceType resource_type,
               AdBlockEngineWrapper* engine) {
              const auto result = engine->ShouldStartRequest(
                  url, resource_type, initiator, "GET",
                  /*aggressive_blocking=*/true,
                  /*previously_matched_rule=*/false,
                  /*previously_matched_exception=*/false,
                  /*previously_matched_important=*/false);
              return result.important ||
                     (result.matched && !result.has_exception);
            },
            url_, initiator_, resource_type_),
        base::BindOnce(&AdBlockTestRuleWaiter::OnRuleChecked,
                       weak_factory_.GetWeakPtr()));
  }

  void OnRuleChecked(bool blocked) {
    if (blocked) {
      run_loop_.Quit();
    }
  }

  const GURL url_;
  const url::Origin initiator_;
  const blink::mojom::ResourceType resource_type_;
  base::RunLoop run_loop_;
  base::ScopedObservation<AdBlockService, AdBlockService::Observer>
      observation_{this};
  base::WeakPtrFactory<AdBlockTestRuleWaiter> weak_factory_{this};
};

}  // namespace

void WaitForAdBlockTestRule(AdBlockService* service,
                            const GURL& url,
                            const url::Origin& initiator,
                            blink::mojom::ResourceType resource_type) {
  AdBlockTestRuleWaiter(service, url, initiator, resource_type).Wait();
}

AdBlockServiceTestObserver::AdBlockServiceTestObserver(
    AdBlockService* service) {
  observation_.Observe(service);
}

AdBlockServiceTestObserver::~AdBlockServiceTestObserver() = default;

void AdBlockServiceTestObserver::WaitForDefault() {
  default_loop_.Run();
}

void AdBlockServiceTestObserver::WaitForAdditional() {
  additional_loop_.Run();
}

void AdBlockServiceTestObserver::Wait(bool is_default_engine) {
  if (is_default_engine) {
    WaitForDefault();
  } else {
    WaitForAdditional();
  }
}

void AdBlockServiceTestObserver::OnFilterListLoaded(
    bool is_default_engine,
    AdBlockService::FilterListLoadResult result) {
  (is_default_engine ? default_loop_ : additional_loop_).Quit();
}

}  // namespace brave_shields
