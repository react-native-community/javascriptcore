/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "JSCSafeSourceURL.h"

#include <algorithm>
#include <string_view>

namespace facebook {
namespace jsc {
namespace detail {

namespace {

constexpr std::string_view kQueryMarker = "//&";

// Splits a URL into the components of the RFC 3986 appendix B regular
// expression, i.e. ^(([^:/?#]+):)?(//([^/?#]*))?([^?#]*)(\?([^#]*))?(#(.*))?
// Like that expression, this accepts any string and does not imply validity.
struct URLParts {
  bool hasScheme = false;
  std::string_view schemeAndAuthority;
  std::string_view path;
  bool hasQuery = false;
  std::string_view query; // Without the leading '?'
  std::string_view fragment; // With the leading '#'
};

URLParts parseURL(std::string_view url) {
  URLParts parts;
  size_t pos = 0;

  size_t schemeEnd = url.find_first_of(":/?#");
  if (schemeEnd != std::string_view::npos && schemeEnd > 0 &&
      url[schemeEnd] == ':') {
    parts.hasScheme = true;
    pos = schemeEnd + 1;
  }

  if (url.substr(pos, 2) == "//") {
    pos = std::min(url.find_first_of("/?#", pos + 2), url.size());
  }
  parts.schemeAndAuthority = url.substr(0, pos);

  size_t pathEnd = std::min(url.find_first_of("?#", pos), url.size());
  parts.path = url.substr(pos, pathEnd - pos);
  pos = pathEnd;

  if (pos < url.size() && url[pos] == '?') {
    parts.hasQuery = true;
    size_t queryEnd = std::min(url.find('#', pos + 1), url.size());
    parts.query = url.substr(pos + 1, queryEnd - pos - 1);
    pos = queryEnd;
  }

  parts.fragment = url.substr(pos);
  return parts;
}

// Converts a JSC-safe URL back to its normal form, as jsc-safe-url's
// toNormalUrl does. A query that follows a JSC-safe path is appended to the
// decoded one.
std::string toNormalURL(std::string_view url) {
  URLParts parts = parseURL(url);
  size_t marker = parts.path.find(kQueryMarker);
  if (marker == std::string_view::npos) {
    return std::string(url);
  }
  std::string result;
  result.reserve(url.size());
  result += parts.schemeAndAuthority;
  result += parts.path.substr(0, marker);
  result += '?';
  result += parts.path.substr(marker + kQueryMarker.size());
  if (!parts.query.empty()) {
    result += '&';
    result += parts.query;
  }
  result += parts.fragment;
  return result;
}

} // namespace

std::string toJSCSafeSourceURL(const std::string& url) {
  URLParts original = parseURL(url);
  if (!original.hasScheme || !original.hasQuery) {
    return url;
  }

  std::string normal = toNormalURL(url);
  URLParts parts = parseURL(normal);
  if (!parts.query.empty() && (parts.path.empty() || parts.path == "/")) {
    return url;
  }

  std::string result;
  result.reserve(normal.size() + kQueryMarker.size() + 8);
  result += parts.schemeAndAuthority;
  result += parts.path;
  if (!parts.query.empty()) {
    result += kQueryMarker;
    // A '?' inside the query is kept by percent-encoding it, so that it is not
    // read as the start of a new query.
    for (char c : parts.query) {
      if (c == '?') {
        result += "%3F";
      } else {
        result += c;
      }
    }
  }
  result += parts.fragment;
  return result;
}

} // namespace detail
} // namespace jsc
} // namespace facebook
