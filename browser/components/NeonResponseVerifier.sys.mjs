/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */

import { Services } from "resource://gre/modules/Services.sys.mjs";

const PUBLIC_KEY = "TgfaW0Sr5DF2YShGEqKgEV/GqQzDAlTB67joQJj6hkM";

function decodeBase64(value) {
  const padded = value + "=".repeat((4 - (value.length % 4)) % 4);
  return Uint8Array.from(atob(padded), character => character.charCodeAt(0));
}

export function NeonResponseVerifier() {}

NeonResponseVerifier.prototype = {
  classID: Components.ID("{7bb9ec33-21da-48fd-92a8-8def187f2f29}"),
  QueryInterface: ChromeUtils.generateQI(["nsIObserver"]),

  observe(subject, topic) {
    if (topic === "app-startup") {
      Services.obs.addObserver(this, "http-on-examine-response");
      return;
    }
    if (topic !== "http-on-examine-response") {
      return;
    }

    const channel = subject.QueryInterface(Ci.nsIHttpChannel);
    const originalURI = channel.originalURI;
    if (!originalURI || originalURI.scheme !== "neon") {
      return;
    }

    channel.suspend();
    this._verify(channel, originalURI).then(valid => {
      if (!valid) {
        channel.cancel(Cr.NS_ERROR_CORRUPTED_CONTENT);
      }
      channel.resume();
    });
  },

  async _verify(channel, originalURI) {
    try {
      const hostname = channel.getResponseHeader("X-Neon-Hostname");
      const expiresText = channel.getResponseHeader("X-Neon-Expires");
      const signatureText = channel.getResponseHeader("X-Neon-Signature");
      const expires = Number(expiresText);
      const now = Math.floor(Date.now() / 1000);
      if (hostname !== originalURI.asciiHost || !Number.isSafeInteger(expires) ||
          expires < now - 5 || expires > now + 300) {
        return false;
      }

      const path = (originalURI.pathQueryRef || "/").split("#", 1)[0];
      const message = new TextEncoder().encode(
        `${hostname}\n${expiresText}\n${path}`
      );
      const key = await crypto.subtle.importKey(
        "raw", decodeBase64(PUBLIC_KEY), { name: "Ed25519" }, false, ["verify"]
      );
      return crypto.subtle.verify(
        { name: "Ed25519" }, key, decodeBase64(signatureText), message
      );
    } catch {
      return false;
    }
  },
};
