/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include <string>

namespace facebook {
namespace jsc {
namespace detail {

/**
 * Since iOS 16.4 and macOS 13.3, JavaScriptCore drops the query string from
 * source URLs in Error.stack (https://bugs.webkit.org/show_bug.cgi?id=250760).
 * Dev servers such as Metro encode bundle options in the query, so stack
 * frames lose the information needed to symbolicate them.
 *
 * This moves the query into the path, as the jsc-safe-url npm package does
 * (https://www.npmjs.com/package/jsc-safe-url), which Metro and React Native
 * accept as an equivalent of the original URL:
 *
 *   http://localhost:8081/index.bundle?platform=ios&dev=true
 *   -> http://localhost:8081/index.bundle//&platform=ios&dev=true
 *
 * Only absolute URLs (with a scheme) are rewritten, since JavaScriptCore keeps
 * the query of URLs it cannot parse. URLs that are already JSC-safe are
 * returned unchanged. A URL with a query and an empty path has no JSC-safe
 * form and is returned unchanged. This never throws.
 */
std::string toJSCSafeSourceURL(const std::string& url);

} // namespace detail
} // namespace jsc
} // namespace facebook
