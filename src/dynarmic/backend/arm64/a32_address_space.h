/* This file is part of the dynarmic project.
 * Copyright (c) 2022 MerryMage
 * SPDX-License-Identifier: 0BSD
 */

#pragma once

#include "dynarmic/backend/arm64/address_space.h"
#include "dynarmic/backend/block_range_information.h"
#include "dynarmic/interface/A32/config.h"

namespace Dynarmic::Backend::Arm64 {

struct EmittedBlockInfo;

class A32AddressSpace final : public AddressSpace {
public:
    explicit A32AddressSpace(const A32::UserConfig& conf);

    IR::Block GenerateIR(IR::LocationDescriptor) const override;

    void InvalidateCacheRanges(const boost::icl::interval_set<u32>& ranges);

    void ClearCache() override;

protected:
    friend class A32Core;

    void EmitPrelude();
    EmitConfig GetEmitConfig() override;
    void RegisterNewBasicBlock(const IR::Block& block, const EmittedBlockInfo& block_info) override;
    CodePtr Revive(IR::LocationDescriptor descriptor) override;

    // The guest instructions a block was translated from.
    struct GuestCode {
        u32 end;
        u64 hash;
    };
    std::optional<u64> HashGuestCode(u32 start, u32 end) const;
    void AddBlockRange(IR::LocationDescriptor descriptor, u32 end);

    const A32::UserConfig conf;
    BlockRangeInformation<u32> block_ranges;
    tsl::robin_map<CodePtr, GuestCode> guest_code;
    tsl::robin_map<IR::LocationDescriptor, BlockVector<CodePtr>> dormant_blocks;
};

}  // namespace Dynarmic::Backend::Arm64
