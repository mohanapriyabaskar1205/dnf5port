// Copyright Contributors to the DNF5 project.
// Copyright (C) 2022 Red Hat, Inc.
// SPDX-License-Identifier: LGPL-2.0-or-later
//
// This file is part of libdnf: https://github.com/rpm-software-management/dnf5/
//
// Libdnf is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 2 of the License, or
// (at your option) any later version.
//
// Libdnf is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with libdnf.  If not, see <https://www.gnu.org/licenses/>.

#include "email_message.hpp"

#include <fmt/chrono.h>
#include <libdnf5/utils/format.hpp>

#include <chrono>
#include <string>

namespace dnf5 {

// TODO(mblaha): use some library to create an email instead of this template
constexpr const char * EMAIL_HEADER_TEMPLATE =
    "Date: {date}\r\n"
    "To: {to}\r\n"
    "From: {from}\r\n"
    "Subject: {subject}\r\n"
    "X-Mailer: dnf5-automatic\r\n"
    "\r\n";

void EmailMessage::set_body(std::stringstream & body) {
    this->body.clear();
    for (std::string line; std::getline(body, line);) {
        this->body.push_back(line);
    }
}

static inline std::string get_tz_offset(const std::time_t &t) {
   struct tm local_tm;
   localtime_r(&t, &local_tm);

   struct tm utc_tm;
   gmtime_r(&t, &utc_tm);

   time_t local_sec = mktime(&local_tm);
   time_t utc_sec = mktime(&utc_tm);
   long offset = static_cast<long>(difftime(local_sec, utc_sec));

   // Compute sign, hours, and minutes
   char tzbuf[16];
   char sign = (offset >= 0) ? '+' : '-';
   offset = std::labs(offset);
   int hours = offset / 3600;
   int mins = (offset % 3600) / 60;

   std::snprintf(tzbuf, sizeof(tzbuf), "%c%02d%02d", sign, hours, mins);

   return std::string(tzbuf);
}

std::string EmailMessage::str() {
    // RFC 5322 requires dates with integral seconds.
    const auto now = std::chrono::time_point_cast<std::chrono::seconds>(std::chrono::system_clock::now());
    std::string date = fmt::format("{:%a, %d %b %Y %H:%M:%S}", now);
    auto t = std::chrono::system_clock::to_time_t(now);
    date = date + " " + get_tz_offset(t);

    std::string to_str;
    for (const auto & eml : to) {
        if (!to_str.empty()) {
            to_str += ", ";
        }
        to_str += eml;
    }

    std::string msg;
    msg = libdnf5::utils::sformat(
        EMAIL_HEADER_TEMPLATE,
        fmt::arg("date", date),
        fmt::arg("to", to_str),
        fmt::arg("from", from),
        fmt::arg("subject", subject));
    for (const auto & line : body) {
        msg.append(line).append("\r\n");
    }

    return msg;
}

}  // namespace dnf5
