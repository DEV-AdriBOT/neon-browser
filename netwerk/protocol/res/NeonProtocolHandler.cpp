/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "NeonProtocolHandler.h"

#include "mozilla/ClearOnShutdown.h"
#include "mozilla/Preferences.h"
#include "nsNetUtil.h"
#include "nsThreadUtils.h"

#define NEON_SCHEME "neon"
#define DEFAULT_NEON_GATEWAY "https://network.neon-dev.space"

namespace mozilla::net {

NS_IMPL_QUERY_INTERFACE(NeonProtocolHandler, nsISubstitutingProtocolHandler,
                        nsIProtocolHandler, nsISupportsWeakReference)
NS_IMPL_ADDREF_INHERITED(NeonProtocolHandler, SubstitutingProtocolHandler)
NS_IMPL_RELEASE_INHERITED(NeonProtocolHandler, SubstitutingProtocolHandler)

StaticMutex NeonProtocolHandler::sMutex;
StaticRefPtr<NeonProtocolHandler> NeonProtocolHandler::sSingleton;

already_AddRefed<NeonProtocolHandler> NeonProtocolHandler::GetSingleton() {
  StaticMutexAutoLock lock(sMutex);
  if (!sSingleton) {
    sSingleton = new NeonProtocolHandler();
    auto clear = [] {
      StaticMutexAutoLock lock(sMutex);
      sSingleton = nullptr;
    };
    if (NS_IsMainThread()) {
      RunOnShutdown(std::move(clear));
    } else {
      NS_DispatchToMainThread(NS_NewRunnableFunction(
          "NeonProtocolHandler::RunOnShutdown",
          [clear = std::move(clear)]() mutable { RunOnShutdown(std::move(clear)); }));
    }
  }
  return do_AddRef(sSingleton);
}

NeonProtocolHandler::NeonProtocolHandler()
    : SubstitutingProtocolHandler(NEON_SCHEME, false) {}

bool NeonProtocolHandler::ResolveSpecialCases(const nsACString& aHost,
                                              const nsACString& aPath,
                                              const nsACString& aPathname,
                                              nsACString& aResult) {
  if (aHost.IsEmpty()) {
    return false;
  }

  nsAutoCString gateway;
  if (NS_FAILED(Preferences::GetCString("neon.gateway", gateway)) ||
      gateway.IsEmpty()) {
    gateway.AssignLiteral(DEFAULT_NEON_GATEWAY);
  }
  while (!gateway.IsEmpty() && gateway.Last() == '/') {
    gateway.Truncate(gateway.Length() - 1);
  }

  aResult.Assign(gateway);
  aResult.AppendLiteral("/edge/");
  aResult.Append(aHost);
  if (aPath.IsEmpty() || aPath.First() != '/') {
    aResult.Append('/');
  }
  aResult.Append(aPath);
  return true;
}

nsresult NeonProtocolHandler::GetSubstitutionInternal(const nsACString& aRoot,
                                                      nsIURI** aResult) {
  nsAutoCString resolved;
  if (!ResolveSpecialCases(aRoot, "/"_ns, "/"_ns, resolved)) {
    return NS_ERROR_MALFORMED_URI;
  }
  return NS_NewURI(aResult, resolved);
}

}  // namespace mozilla::net
