/* This file is part of the dynarmic project.
 * Copyright (c) 2018 MerryMage
 * SPDX-License-Identifier: 0BSD
 */

#pragma once

#include <set>

#include <boost/icl/interval_map.hpp>
#include <boost/icl/interval_set.hpp>
#include <tsl/robin_set.h>

#include "dynarmic/backend/block_arena.h"
#include "dynarmic/ir/location_descriptor.h"

namespace Dynarmic::Backend {

template<typename ProgramCounterType>
class BlockRangeInformation {
public:
    void AddRange(boost::icl::discrete_interval<ProgramCounterType> range, IR::LocationDescriptor location);
    void ClearCache();
    tsl::robin_set<IR::LocationDescriptor> InvalidateRanges(const boost::icl::interval_set<ProgramCounterType>& ranges);

private:
    using LocationSet = std::set<IR::LocationDescriptor, std::less<IR::LocationDescriptor>, BlockAllocator<IR::LocationDescriptor>>;

    boost::icl::interval_map<ProgramCounterType,
                             LocationSet,
                             boost::icl::partial_absorber,
                             std::less,
                             boost::icl::inplace_plus,
                             boost::icl::inter_section,
                             typename boost::icl::interval_type_default<ProgramCounterType, std::less>::type,
                             BlockAllocator>
        block_ranges;
};

}  // namespace Dynarmic::Backend
