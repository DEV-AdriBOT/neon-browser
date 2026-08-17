/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

#ifndef NeonProtocolHandler_h_
#define NeonProtocolHandler_h_

#include "SubstitutingProtocolHandler.h"
#include "mozilla/StaticMutex.h"
#include "nsIProtocolHandler.h"
#include "nsISubstitutingProtocolHandler.h"
#include "nsWeakReference.h"

namespace mozilla::net {

class NeonProtocolHandler final : public nsISubstitutingProtocolHandler,
                                  public SubstitutingProtocolHandler,
                                  public nsSupportsWeakReference {
 public:
  NS_DECL_ISUPPORTS_INHERITED
  NS_FORWARD_NSIPROTOCOLHANDLER(SubstitutingProtocolHandler::)
  NS_FORWARD_NSISUBSTITUTINGPROTOCOLHANDLER(SubstitutingProtocolHandler::)

  static already_AddRefed<NeonProtocolHandler> GetSingleton();

 private:
  NeonProtocolHandler();
  ~NeonProtocolHandler() = default;

  [[nodiscard]] bool ResolveSpecialCases(const nsACString& aHost,
                                         const nsACString& aPath,
                                         const nsACString& aPathname,
                                         nsACString& aResult) override;
  [[nodiscard]] nsresult GetSubstitutionInternal(const nsACString& aRoot,
                                                 nsIURI** aResult) override;

  static StaticMutex sMutex;
  static StaticRefPtr<NeonProtocolHandler> sSingleton MOZ_GUARDED_BY(sMutex);
};

}  // namespace mozilla::net

#endif
