// SPDX-License-Identifier: MIT
// Copyright (c) 2026 廖宇康(夏空真宇/iamvictor)
// License: MIT (see LICENSE)
#pragma once

namespace kawaii_internal::hsm
{
// MAKR: modifiers
struct initial final {};
struct terminal final {};
template <typename State> struct parent final {};
template <typename Function> struct entry final {};
template <typename Function> struct active final {};
template <typename Function> struct exit final {};
// MARK: state
template <typename State, typename... Modifiers>
struct state final {};
template <typename... States>
struct states final {};
// MARK: rules
template <typename... Cond>
struct guard final {};
template <typename FromState, typename Event, typename ToState, typename Guard = guard<>, typename... Action>
struct transition final {};
template <typename WhenState, typename Event, typename Action>
struct internal final {};
template <typename... rule>
struct rules final {};
// MARK: definition
template <typename States, typename Rules>
struct definition final
{
    using states_type = States;
    using rules_type = Rules;
};
// MAKR: detail
namespace machine_detail
{
template <typename Definition>
struct configuration final
{
};
}
using namespace machine_detail;
// MARK: machine
template <typename Definition, typename Context = void>
class machine final
{
private:
    configuration<Definition> m_config {};
    bool m_initiated { false };
    bool m_terminated { false };
};
}
namespace kawaii::hsm
{
using ::kawaii_internal::hsm::initial;
using ::kawaii_internal::hsm::terminal;
using ::kawaii_internal::hsm::parent;
using ::kawaii_internal::hsm::entry;
using ::kawaii_internal::hsm::active;
using ::kawaii_internal::hsm::exit;
using ::kawaii_internal::hsm::state;
using ::kawaii_internal::hsm::states;
using ::kawaii_internal::hsm::guard;
using ::kawaii_internal::hsm::transition;
using ::kawaii_internal::hsm::internal;
using ::kawaii_internal::hsm::rules;
using ::kawaii_internal::hsm::definition;
using ::kawaii_internal::hsm::machine;
}
