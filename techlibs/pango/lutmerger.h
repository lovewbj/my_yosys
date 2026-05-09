// lutmerger.h
#pragma once

#include "lut.h"
#include "lutset.h"
#include <vector>
#include <map>
#include <utility>

class LutMerger {
private:

    // ??????????????????????????????
    std::pair<std::vector<int>, std::vector<int>> findCommonAndExtraInputs(
        const std::vector<int>& inputs_small, const std::vector<int>& inputs_large) const;

    // ????????????????LUT??????????????????????
   // ??lutmerger.h????????????
    std::vector<bool> buildProjectedTruthTable(
        const std::vector<bool>& truth_table_large,
        int large_input_size,
        const std::vector<int>& common_inputs_indices,      // ?????????????
        const std::vector<int>& extra_inputs_indices,       // ??????????????  
        const std::vector<int>& extra_inputs_fixed_values) const; // ?????????????

    // ???????????????????????????????
    bool compareTruthTables(const std::vector<bool>& tt1, const std::vector<bool>& tt2) const;

    //
    bool checkAllRemainingInputs(
        const std::shared_ptr<Lut>& lut_large, int large_input_size,
        const std::vector<int>& common_inputs_indices,
        const std::vector<int>& extra_inputs_indices,
        int fixed_idx, int fixed_value,
        const std::shared_ptr<Lut>& lut_small) const;

    // ???????????????????
    bool hasCommonInputs(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const;
    int getUnionInputSize(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const;
    std::vector<int> getInputUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const;

    //????????
    int findFixedInputIndex(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large,
        const std::vector<int>& common_inputs_indices,
        const std::vector<int>& extra_inputs_indices) const;

    std::vector<int> buildMergedInputs(const std::vector<int>& common_inputs,
        const std::vector<int>& extra_inputs,
        int fixed_input_idx) const;

    std::vector<bool> buildMergedTruthTable(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large,
        const std::vector<int>& new_inputs,
        const std::vector<int>& common_inputs,
        const std::vector<int>& extra_inputs,
        int fixed_input_idx) const;

    // ???????????????????
    std::shared_ptr<Lut> mergeLutsByUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const;
    std::vector<bool> buildMergedTruthTableForUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2,
        const std::vector<int>& input_union,
        const std::vector<int>& new_inputs) const;

public:
    LutMerger() = default;

    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>>
        findOptimalMergePairsWithUsed(const std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>>& all_pairs, std::unordered_set<std::shared_ptr<Lut>>& used_luts) const;
    // ???????????????LUT?????????LUT?????
    bool canMergeByContainment(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large) const;
    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> findMergeableLutsByContainment(const LutSet& lut_set, std::vector<std::shared_ptr<Lut>>& all_luts) const;

    // ?????????????й?????????????????С<=5
    bool canMergeByUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const;
    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> findMergeableLutsByUnion(const LutSet& lut_set, std::vector<std::shared_ptr<Lut>>& all_luts) const;

    // ????????????????
    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> findMergeableLuts(const LutSet& lut_set) const;
    // ??????????
    void generateMergeReport(LutSet& lut_set,
        const std::map<int, SigBit>& id_to_port, std::vector<std::shared_ptr<Lut>>& luts_to_remove, std::vector<std::shared_ptr<Lut>>& luts_to_create) const;
    // ???????
    std::shared_ptr<Lut> mergeLutsByContainment(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large) const;

    bool performMerging(LutSet& lut_set, const std::map<int, SigBit>& id_to_port, std::vector<std::shared_ptr<Lut>>& luts_to_remove, std::vector<std::shared_ptr<Lut>>& luts_to_create, std::vector<std::shared_ptr<Lut>>& all_luts, std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> mergeable_pairs) const;

    // ??????????????????
    bool performMergingByUnion(LutSet& lut_set, const std::map<int, SigBit>& id_to_port, std::vector<std::shared_ptr<Lut>>& luts_to_remove, std::vector<std::shared_ptr<Lut>>& luts_to_create, std::vector<std::shared_ptr<Lut>>& all_luts, std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> mergeable_pairs) const;

    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> findMergeableLutsByUnion1(const LutSet& /*lut_set*/,
                                    std::vector<std::shared_ptr<Lut>>& all_luts) const;

    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> findMergeableLutsByContainment1(const LutSet& /*lut_set*/,
                                          std::vector<std::shared_ptr<Lut>>& all_luts) const ;
                
    bool haveRelevantCommonInput(
    const std::shared_ptr<Lut>& lut1,
    const std::shared_ptr<Lut>& lut2) const;
};