// lutmerger.cc
#include "lutmerger.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cmath>
#include<set>
#include <chrono>

std::pair<std::vector<int>, std::vector<int>> LutMerger::findCommonAndExtraInputs(
    const std::vector<int>& inputs_small, const std::vector<int>& inputs_large) const {

    std::vector<int> common_inputs;
    std::vector<int> extra_inputs;

    // Step 1: ???? inputs_small??????????? inputs_large ????????????????????
    // ???? common_inputs ????? = inputs_small ?????
    for (int input : inputs_small) {
        if (std::find(inputs_large.begin(), inputs_large.end(), input) != inputs_large.end()) {
            common_inputs.push_back(input);
        }
    }

    // Step 2: ???? inputs_large????????? inputs_small ?е?????????????
    // ???? extra_inputs ????? = inputs_large ?ж??е????????
    for (int input : inputs_large) {
        if (std::find(inputs_small.begin(), inputs_small.end(), input) == inputs_small.end()) {
            extra_inputs.push_back(input);
        }
    }

    return std::make_pair(common_inputs, extra_inputs);
}

std::vector<bool> LutMerger::buildProjectedTruthTable(
    const std::vector<bool>& truth_table_large,
    int large_input_size,
    const std::vector<int>& common_inputs_indices,
    const std::vector<int>& extra_inputs_indices,
    const std::vector<int>& extra_inputs_fixed_values) const {

    int small_input_size = common_inputs_indices.size();
    std::vector<bool> projected_tt(1 << small_input_size, false);
    int large_tt_size = 1 << large_input_size;
    for (int large_input_combination = 0; large_input_combination < (1 << large_input_size); large_input_combination++) {
        // ??????????????????????
        bool extra_inputs_match = true;
        for (size_t i = 0; i < extra_inputs_fixed_values.size(); i++) {
            int extra_input_index = extra_inputs_indices[i];
            int expected_value = extra_inputs_fixed_values[i];

            int actual_value = (large_input_combination >> (extra_input_index)) & 1;

            if (actual_value != expected_value) {
                extra_inputs_match = false;
                break;
            }
        }

        if (!extra_inputs_match) continue;

        // ????????????????????????СLUT?????????
        int small_input_combination = 0;
        for (int i = 0; i < small_input_size; i++) {
            int input_index = common_inputs_indices[i];
            int bit_value = (large_input_combination >> (input_index)) & 1;
            small_input_combination |= (bit_value << (i));
        }
        // ??????????Χ??
        if (small_input_combination < projected_tt.size()) {
            projected_tt[small_input_combination] = truth_table_large[large_input_combination];
        }
    }
    return projected_tt;
}

bool LutMerger::compareTruthTables(const std::vector<bool>& tt1, const std::vector<bool>& tt2) const {
    if (tt1.size() != tt2.size()) return false;

    for (size_t i = 0; i < tt1.size(); i++) {
        if (tt1[i] != tt2[i]) return false;
    }

    return true;
}

bool LutMerger::checkAllRemainingInputs(
    const std::shared_ptr<Lut>& lut_large, int large_input_size,
    const std::vector<int>& common_inputs_indices,
    const std::vector<int>& extra_inputs_indices,
    int fixed_idx, int fixed_value,
    const std::shared_ptr<Lut>& lut_small) const {

    int num_extra_inputs = extra_inputs_indices.size();
    int num_remaining = num_extra_inputs - 1;

    // ???????????????????????????
    if (num_remaining == 0) {
        std::vector<int> fixed_values(num_extra_inputs, -1);
        fixed_values[fixed_idx] = fixed_value;

        std::vector<bool> projected_tt = buildProjectedTruthTable(
            lut_large->getTruthTable(), large_input_size,
            common_inputs_indices, extra_inputs_indices, fixed_values);

        return compareTruthTables(projected_tt, lut_small->getTruthTable());
    }

    // ?????????????????????????????????????
    for (int remaining_comb = 0; remaining_comb < (1 << num_remaining); remaining_comb++) {
        std::vector<int> fixed_values(num_extra_inputs, -1);
        fixed_values[fixed_idx] = fixed_value;


        // ????????????????
        int remaining_idx = 0;
        for (int i = 0; i < num_extra_inputs; i++) {
            if (i == fixed_idx) continue;
            fixed_values[i] = (remaining_comb >> (num_remaining - 1 - remaining_idx)) & 1;
            remaining_idx++;
        }

        std::vector<bool> projected_tt = buildProjectedTruthTable(
            lut_large->getTruthTable(), large_input_size,
            common_inputs_indices, extra_inputs_indices, fixed_values);

        if (!compareTruthTables(projected_tt, lut_small->getTruthTable())) {
            return false;
        }
    }

    return true;
}
bool LutMerger::canMergeByContainment(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large) const {
    if (!lut_small || !lut_large) return false;

    int small_input_size = lut_small->getInputSize();
    int large_input_size = lut_large->getInputSize();

    if (large_input_size <= small_input_size) return false;

    if (lut_small->getTruthTableSize() != (1 << small_input_size) ||
        lut_large->getTruthTableSize() != (1 << large_input_size)) {
        return false;
    }

    std::vector<int> inputs_small = lut_small->getInput();
    std::vector<int> inputs_large = lut_large->getInput();

    // 检查是否有共同端口
    bool has_common = false;
    for (int input : inputs_small) {
        if (std::find(inputs_large.begin(), inputs_large.end(), input) != inputs_large.end()) {
            has_common = true;
            break;
        }
    }

    if (!has_common) {
        return false; // 没有共同端口，无法合并
    }

    auto [common_inputs, extra_inputs] = findCommonAndExtraInputs(inputs_small, inputs_large);


    if (common_inputs.size() != inputs_small.size()) {
        return false;
    }


    std::vector<int> common_inputs_indices;
    for (int input : common_inputs) {
        auto it = std::find(inputs_large.begin(), inputs_large.end(), input);
        if (it != inputs_large.end()) {
            common_inputs_indices.push_back(std::distance(inputs_large.begin(), it));
        }
    }

    std::vector<int> extra_inputs_indices;
    for (int input : extra_inputs) {
        auto it = std::find(inputs_large.begin(), inputs_large.end(), input);
        if (it != inputs_large.end()) {
            extra_inputs_indices.push_back(std::distance(inputs_large.begin(), it));
        }
    }
    for (size_t fixed_idx = 0; fixed_idx < extra_inputs.size(); fixed_idx++) {

        if (checkAllRemainingInputs(lut_large, large_input_size,
            common_inputs_indices, extra_inputs_indices,
            fixed_idx, 0, lut_small)) {
            return true;
        }
    }

    return false;
}

std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> LutMerger::findMergeableLutsByContainment(const LutSet& lut_set, std::vector<std::shared_ptr<Lut>>& all_luts) const {

    std::cout << "start to merge by method ONE" << std::endl;

    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> mergeable_pairs;



    for (size_t i = 0; i < all_luts.size(); i++) {
        for (size_t j = i + 1; j < all_luts.size(); j++) {
            std::shared_ptr<Lut> lut1 = all_luts[i];
            std::shared_ptr<Lut> lut2 = all_luts[j];

            if (canMergeByContainment(lut1, lut2)) {
                mergeable_pairs.push_back(std::make_pair(lut1, lut2));
            }
            else if (canMergeByContainment(lut2, lut1)) {
                mergeable_pairs.push_back(std::make_pair(lut2, lut1));
            }
        }
    }

    return mergeable_pairs;
}

bool LutMerger::hasCommonInputs(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const {
    if (!lut1 || !lut2) return false;

    std::vector<int> inputs1 = lut1->getInput();
    std::vector<int> inputs2 = lut2->getInput();

    for (int input1 : inputs1) {
        if (std::find(inputs2.begin(), inputs2.end(), input1) != inputs2.end()) {
            return true;
        }
    }

    return false;
}

int LutMerger::getUnionInputSize(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const {
    if (!lut1 || !lut2) return 0;

    std::vector<int> inputs1 = lut1->getInput();
    std::vector<int> inputs2 = lut2->getInput();

    // ??ü????????
    std::set<int> union_set;
    union_set.insert(inputs1.begin(), inputs1.end());
    union_set.insert(inputs2.begin(), inputs2.end());

    return union_set.size();
}

std::vector<int> LutMerger::getInputUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const {
    std::vector<int> result;

    if (!lut1 || !lut2) return result;

    std::vector<int> inputs1 = lut1->getInput();
    std::vector<int> inputs2 = lut2->getInput();

    // ??ü????????
    std::set<int> union_set;
    union_set.insert(inputs1.begin(), inputs1.end());
    union_set.insert(inputs2.begin(), inputs2.end());

    // ?????????
    result.assign(union_set.begin(), union_set.end());

    return result;
}

bool LutMerger::canMergeByUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const {
    // ???????
    if (!lut1 || !lut2) return false;

    // ???????й???????
    if (!hasCommonInputs(lut1, lut2)) return false;

    // ???????????С???С?????5
    int union_size = getUnionInputSize(lut1, lut2);
    return union_size <= 5;
}

std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> LutMerger::findMergeableLutsByUnion(const LutSet& lut_set, std::vector<std::shared_ptr<Lut>>& all_luts) const {
    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> mergeable_pairs;

    for (size_t i = 0; i < all_luts.size(); i++) {
        std::shared_ptr<Lut> lut1 = all_luts[i];
        if (lut1->getInputSize() == 6) continue;
        for (size_t j = i + 1; j < all_luts.size(); j++) {
            std::shared_ptr<Lut> lut2 = all_luts[j];
            if (lut2->getInputSize() == 6) continue;

            if (canMergeByUnion(lut1, lut2)) {
                std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>> ordered_pair =
                    (lut1->getInputSize() < lut2->getInputSize()) ?
                    std::make_pair(lut1, lut2) : std::make_pair(lut2, lut1);

                mergeable_pairs.push_back(ordered_pair);
            }
        }
    }

    return mergeable_pairs;
}


int LutMerger::findFixedInputIndex(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large,
    const std::vector<int>& common_inputs_indices,
    const std::vector<int>& extra_inputs_indices) const {
    for (size_t i = 0; i < extra_inputs_indices.size(); i++) {
        if (checkAllRemainingInputs(lut_large, lut_large->getInputSize(),
            common_inputs_indices, extra_inputs_indices,
            i, 0, lut_small)) {
            return i;
        }
    }
    return -1;
}

std::vector<int> LutMerger::buildMergedInputs(const std::vector<int>& common_inputs,
    const std::vector<int>& extra_inputs,
    int fixed_input_idx) const {
    std::vector<int> new_inputs = common_inputs;

    // ????????????????????????????????
    for (size_t i = 0; i < extra_inputs.size(); i++) {
        if (i != fixed_input_idx) {
            new_inputs.push_back(extra_inputs[i]);
        }
    }
    // ???????????????6??????????????
    while (new_inputs.size() < 5) {
        new_inputs.push_back(-1); // -1 ??????????
    }
    // ??????????????
    new_inputs.push_back(extra_inputs[fixed_input_idx]);

    return new_inputs;
}

std::vector<bool> LutMerger::buildMergedTruthTable(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large,
    const std::vector<int>& new_inputs,
    const std::vector<int>& common_inputs,
    const std::vector<int>& extra_inputs,
    int fixed_input_idx) const {
    std::vector<bool> merged_truth_table(64, false);
    const auto& truth_table_small = lut_small->getTruthTable();
    const auto& truth_table_large = lut_large->getTruthTable();

    int small_input_size = lut_small->getInputSize();
    int large_input_size = lut_large->getInputSize();

    std::vector<int> inputs_large = lut_large->getInput();

    std::vector<int> new_to_large_mapping(6, -1);
    for (int i = 0; i < 6; i++) {
        if (new_inputs[i] == -1) continue; // ???????????

        auto it = std::find(inputs_large.begin(), inputs_large.end(), new_inputs[i]);
        if (it != inputs_large.end()) {
            new_to_large_mapping[i] = std::distance(inputs_large.begin(), it);
        }
    }

    for (int i = 0; i < 32; i++) {
        int small_input_combination = 0;
        for (int j = 0; j < small_input_size; j++) {
            int input_id = common_inputs[j];
            auto it = std::find(new_inputs.begin(), new_inputs.end(), input_id);
            if (it != new_inputs.end()) {
                int pos = std::distance(new_inputs.begin(), it);
                int bit_value = (i >> (pos)) & 1;
                small_input_combination |= (bit_value << (j));
            }
        }
        merged_truth_table[i] = truth_table_small[small_input_combination];
    }

    for (int i = 32; i < 64; i++) {
        int large_input_combination = 0;

        for (int new_pos = 0; new_pos < 6; new_pos++) {
            int large_pos = new_to_large_mapping[new_pos];
            if (large_pos == -1) continue; // ???????????

            int bit_value = (i >> (new_pos)) & 1;
            large_input_combination |= (bit_value << (large_pos));
        }

        merged_truth_table[i] = truth_table_large[large_input_combination];
    }

    return merged_truth_table;
}

bool LutMerger::performMerging(LutSet& lut_set, const std::map<int, SigBit>& id_to_port, std::vector<std::shared_ptr<Lut>>& luts_to_remove, std::vector<std::shared_ptr<Lut>>& luts_to_create, std::vector<std::shared_ptr<Lut>>& all_luts, std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> mergeable_pairs) const {
    std::cout << "Start methord 1 to merge" << std::endl;

    if (mergeable_pairs.empty()) {
        std::cout << "No mergeable LUT pairs found." << std::endl;
        return false;
    }

    std::cout << "Found " << mergeable_pairs.size() << " mergeable LUT pairs." << std::endl;
    for (const auto& pair : mergeable_pairs) {
        std::shared_ptr<Lut> lut_small = pair.first;
        std::shared_ptr<Lut> lut_large = pair.second;
        std::shared_ptr<Lut> merged_lut = mergeLutsByContainment(lut_small, lut_large);
        if (merged_lut)
        {
            //lut_set.add_lut("GTP_LUT6D", merged_lut);
            // lut_set.remove_lut(lut1->getType(), lut1);
            // lut_set.remove_lut(lut2->getType(), lut2);
            luts_to_create.push_back(merged_lut);
            luts_to_remove.push_back(lut_small);
            luts_to_remove.push_back(lut_large);
        }
    }
    return true;
}

std::shared_ptr<Lut> LutMerger::mergeLutsByContainment(const std::shared_ptr<Lut>& lut_small, const std::shared_ptr<Lut>& lut_large) const {
    if (!lut_small || !lut_large) return nullptr;

    int small_input_size = lut_small->getInputSize();
    int large_input_size = lut_large->getInputSize();

    if (large_input_size <= small_input_size) return nullptr;

    if (lut_small->getTruthTableSize() != (1 << small_input_size) ||
        lut_large->getTruthTableSize() != (1 << large_input_size)) {
        return nullptr;
    }

    std::vector<int> inputs_small = lut_small->getInput();
    std::vector<int> inputs_large = lut_large->getInput();

    auto [common_inputs, extra_inputs] = findCommonAndExtraInputs(inputs_small, inputs_large);

    if (common_inputs.size() != inputs_small.size()) {
        return nullptr;
    }

    std::vector<int> common_inputs_indices;
    for (int input : common_inputs) {
        auto it = std::find(inputs_large.begin(), inputs_large.end(), input);
        if (it != inputs_large.end()) {
            common_inputs_indices.push_back(std::distance(inputs_large.begin(), it));
        }
    }

    std::vector<int> extra_inputs_indices;
    for (int input : extra_inputs) {
        auto it = std::find(inputs_large.begin(), inputs_large.end(), input);
        if (it != inputs_large.end()) {
            extra_inputs_indices.push_back(std::distance(inputs_large.begin(), it));
        }
    }

    int fixed_input_idx = findFixedInputIndex(lut_small, lut_large,
        common_inputs_indices, extra_inputs_indices);
    if (fixed_input_idx == -1) return nullptr;

    std::vector<int> new_inputs = buildMergedInputs(common_inputs, extra_inputs, fixed_input_idx);

    std::string merged_name = "merged_" + lut_small->getName() + "_" + lut_large->getName();
    // std::shared_ptr<Lut> merged_lut = new Lut("GTP_LUT6D", merged_name, {}, new_inputs, {});
    auto merged_lut = std::make_shared<Lut>("GTP_LUT6D", merged_name, std::vector<bool>(), new_inputs, std::vector<int>());

    // ?????????????LUT???????
    merged_lut->addOutput(lut_small->getOutput()[0]);
    merged_lut->addOutput(lut_large->getOutput()[0]);

    // ???????????????
    std::vector<bool> merged_truth_table = buildMergedTruthTable(lut_small, lut_large, new_inputs,
        common_inputs, extra_inputs, fixed_input_idx);
    merged_lut->setTruthTable(merged_truth_table);
    return merged_lut;
}

std::shared_ptr<Lut> LutMerger::mergeLutsByUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2) const {
    if (!lut1 || !lut2) return nullptr;

    if (!canMergeByUnion(lut1, lut2)) {
        return nullptr;
    }

    std::vector<int> input_union = getInputUnion(lut1, lut2);

    std::vector<int> new_inputs = input_union;

    while (new_inputs.size() < 5) {
        new_inputs.push_back(-1);
    }

    new_inputs.push_back(-2);

    std::string merged_name = "merged_union_" + lut1->getName() + "_" + lut2->getName();
    // std::shared_ptr<Lut> merged_lut = new Lut("GTP_LUT6D", merged_name, {}, new_inputs, {});
    auto merged_lut = std::make_shared<Lut>("GTP_LUT6D", merged_name, std::vector<bool>(), new_inputs, std::vector<int>());

    merged_lut->addOutput(lut1->getOutput()[0]); // Z5: LUT1?????
    merged_lut->addOutput(lut2->getOutput()[0]); // Z: LUT2?????

    // ???????????????
    std::vector<bool> merged_truth_table = buildMergedTruthTableForUnion(lut1, lut2, input_union, new_inputs);
    merged_lut->setTruthTable(merged_truth_table);


    return merged_lut;
}

std::vector<bool> LutMerger::buildMergedTruthTableForUnion(const std::shared_ptr<Lut>& lut1, const std::shared_ptr<Lut>& lut2,
    const std::vector<int>& input_union,
    const std::vector<int>& new_inputs) const {
    std::vector<bool> merged_truth_table(64, false);
    const auto& truth_table1 = lut1->getTruthTable();
    const auto& truth_table2 = lut2->getTruthTable();

    int input1_size = lut1->getInputSize();
    int input2_size = lut2->getInputSize();

    std::vector<int> inputs1 = lut1->getInput();
    std::vector<int> inputs2 = lut2->getInput();

    for (int i = 0; i < 32; i++) {
        int lut1_input_combination = 0;
        for (int j = 0; j < input1_size; j++) {
            int input_id = inputs1[j];
            auto it = std::find(new_inputs.begin(), new_inputs.end(), input_id);
            if (it != new_inputs.end()) {
                int new_pos = std::distance(new_inputs.begin(), it);
                int bit_value = (i >> (new_pos)) & 1;
                lut1_input_combination |= (bit_value << (j));
            }
        }
        merged_truth_table[i] = truth_table1[lut1_input_combination];
    }

    for (int i = 32; i < 64; i++) {
        int lut2_input_combination = 0;
        for (int j = 0; j < input2_size; j++) {
            int input_id = inputs2[j];
            auto it = std::find(new_inputs.begin(), new_inputs.end(), input_id);
            if (it != new_inputs.end()) {
                int new_pos = std::distance(new_inputs.begin(), it);
                int bit_value = ((i - 32) >> (new_pos)) & 1;
                lut2_input_combination |= (bit_value << (j));
            }
        }
        merged_truth_table[i] = truth_table2[lut2_input_combination];
    }
    return merged_truth_table;
}

bool LutMerger::performMergingByUnion(LutSet& lut_set, const std::map<int, SigBit>& id_to_port, std::vector<std::shared_ptr<Lut>>& luts_to_remove, std::vector<std::shared_ptr<Lut>>& luts_to_create, std::vector<std::shared_ptr<Lut>>& all_luts, std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> mergeable_pairs) const {
    std::cout << "Start methord 2 to merge" << std::endl;

    if (mergeable_pairs.empty()) {
        std::cout << "No mergeable LUT pairs found for union merging." << std::endl;
        return false;
    }

    for (const auto& pair : mergeable_pairs) {
        std::shared_ptr<Lut> lut1 = pair.first;
        std::shared_ptr<Lut> lut2 = pair.second;
        std::shared_ptr<Lut> merged_lut = mergeLutsByUnion(lut1, lut2);
        if (merged_lut) {
            //lut_set.add_lut("GTP_LUT6D", merged_lut);
            // lut_set.remove_lut(lut1->getType(), lut1);
            // lut_set.remove_lut(lut2->getType(), lut2);
            luts_to_create.push_back(merged_lut);
            luts_to_remove.push_back(lut1);
            luts_to_remove.push_back(lut2);
        }
    }
    return true;
}

void LutMerger::generateMergeReport(LutSet& lut_set,
    const std::map<int, SigBit>& id_to_port,
    std::vector<std::shared_ptr<Lut>>& luts_to_remove,
    std::vector<std::shared_ptr<Lut>>& luts_to_create) const {

    const auto& lut_map = lut_set.get_lut_map();
    std::vector<std::shared_ptr<Lut>> all_luts;
    std::cout << "prepare to merge" << std::endl;

    for (const auto& pair : lut_map) {
        for (std::shared_ptr<Lut> lut : pair.second) {
            all_luts.push_back(lut);
        }
    }
    if (all_luts.size() <= 200000)
    {
        // 获取所有可合并的对
        auto start = std::chrono::high_resolution_clock::now();
        auto mergeable_by_containment = findMergeableLutsByContainment1(lut_set, all_luts);
        auto end = std::chrono::high_resolution_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        std::cout << "耗时1: " << ms << " ms\n";
        start = std::chrono::high_resolution_clock::now();
        auto mergeable_by_union = findMergeableLutsByUnion1(lut_set, all_luts);
        end = std::chrono::high_resolution_clock::now();
        ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        std::cout << "耗时2: " << ms << " ms\n";

        std::cout << "Found " << mergeable_by_containment.size() << " containment merge pairs" << std::endl;
        std::cout << "Found " << mergeable_by_union.size() << " union merge pairs" << std::endl;
        start = std::chrono::high_resolution_clock::now();
        // 创建一个共享的已使用LUT集合，确保一个LUT只参与一次合并
        std::unordered_set<std::shared_ptr<Lut>> used_luts;

        // 对包含关系的合并对应用贪心算法，并记录已使用的LUT
        auto optimal_union_pairs = findOptimalMergePairsWithUsed(mergeable_by_union, used_luts);
        //std::cout << "Selected " << optimal_containment_pairs.size() << " optimal containment pairs" << std::endl;

        // 对并集关系的合并对应用贪心算法，排除已经使用的LUT
        auto optimal_containment_pairs = findOptimalMergePairsWithUsed(mergeable_by_containment, used_luts);
        //std::cout << "Selected " << optimal_union_pairs.size() << " optimal union pairs" << std::endl;
        end = std::chrono::high_resolution_clock::now();
        ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        std::cout << "耗时3: " << ms << " ms\n";


        // ✅ 关键新增：过滤掉没有相关公共输入的对
        optimal_containment_pairs.erase(
            std::remove_if(optimal_containment_pairs.begin(), optimal_containment_pairs.end(),
                [this](const auto& p) { return !haveRelevantCommonInput(p.first, p.second); }),
            optimal_containment_pairs.end()
        );

        optimal_union_pairs.erase(
            std::remove_if(optimal_union_pairs.begin(), optimal_union_pairs.end(),
                [this](const auto& p) { return !haveRelevantCommonInput(p.first, p.second); }),
            optimal_union_pairs.end()
        );


        // 使用原有的合并函数
        performMergingByUnion(lut_set, id_to_port, luts_to_remove, luts_to_create, all_luts, optimal_union_pairs);
        performMerging(lut_set, id_to_port, luts_to_remove, luts_to_create, all_luts, optimal_containment_pairs);
    }
    else
    {
        // 获取所有可合并的对
        auto start = std::chrono::high_resolution_clock::now();
        auto end = std::chrono::high_resolution_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        auto mergeable_by_union = findMergeableLutsByUnion1(lut_set, all_luts);
        start = std::chrono::high_resolution_clock::now();
        std::cout << "Found " << mergeable_by_union.size() << " union merge pairs" << std::endl;
        // 创建一个共享的已使用LUT集合，确保一个LUT只参与一次合并
        std::unordered_set<std::shared_ptr<Lut>> used_luts;

        // 对并集关系的合并对应用贪心算法，排除已经使用的LUT
        auto optimal_union_pairs = findOptimalMergePairsWithUsed(mergeable_by_union, used_luts);


        optimal_union_pairs.erase(
            std::remove_if(optimal_union_pairs.begin(), optimal_union_pairs.end(),
                [this](const auto& p) { return !haveRelevantCommonInput(p.first, p.second); }),
            optimal_union_pairs.end()
        );


        std::cout << "Selected " << optimal_union_pairs.size() << " optimal union pairs" << std::endl;
        end = std::chrono::high_resolution_clock::now();
        ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
        std::cout << "耗时3: " << ms << " ms\n";
        // 使用原有的合并函数
        performMergingByUnion(lut_set, id_to_port, luts_to_remove, luts_to_create, all_luts, optimal_union_pairs);
    }
}
// 使用贪心算法选择最优的合并对，考虑已使用的LUT
std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>>
LutMerger::findOptimalMergePairsWithUsed(const std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>>& all_pairs,
    std::unordered_set<std::shared_ptr<Lut>>& used_luts) const {

    if (all_pairs.empty()) return {};

    // 统计每个LUT的度数（出现在多少个可合并对中）
    std::unordered_map<std::shared_ptr<Lut>, int> degree;
    for (const auto& pair : all_pairs) {
        // 只考虑尚未使用的LUT
        if (!used_luts.count(pair.first) && !used_luts.count(pair.second)) {
            degree[pair.first]++;
            degree[pair.second]++;
        }
    }

    // 按边的权重排序（度数之和较小的优先）
    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> sorted_pairs = all_pairs;
    std::sort(sorted_pairs.begin(), sorted_pairs.end(),
        [&](const auto& a, const auto& b) {
            int weight_a = degree[a.first] + degree[a.second];
            int weight_b = degree[b.first] + degree[b.second];
            return weight_a < weight_b;
        });

    // 贪心选择
    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> result;

    for (const auto& pair : sorted_pairs) {
        if (!used_luts.count(pair.first) && !used_luts.count(pair.second)) {
            result.push_back(pair);
            used_luts.insert(pair.first);
            used_luts.insert(pair.second);

            // 快速终止：如果所有LUT都已使用，提前退出
            if (used_luts.size() >= degree.size()) break;
        }
    }

    return result;
}


std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>>
LutMerger::findMergeableLutsByUnion1(const LutSet& /*lut_set*/,
                                    std::vector<std::shared_ptr<Lut>>& all_luts) const {
    // 局部辅助结构：紧凑存储最多5个已排序输入
    struct CompactInputs {
        std::array<int, 5> data;
        int size = 0;

        explicit CompactInputs(const std::vector<int>& inputs) {
            if (inputs.empty()) return;
            size = static_cast<int>(std::min(inputs.size(), static_cast<size_t>(5)));
            std::copy(inputs.begin(), inputs.begin() + size, data.begin());
            std::sort(data.begin(), data.begin() + size);
            // 去重（防御性编程）
            auto last = std::unique(data.begin(), data.begin() + size);
            size = static_cast<int>(last - data.begin());
        }

        // 返回 {是否有公共输入, 并集大小}
        std::pair<bool, int> mergeInfoWith(const CompactInputs& other) const {
            if (size == 0 || other.size == 0) {
                return {false, size + other.size};
            }

            int i = 0, j = 0;
            int common = 0;
            int union_size = 0;

            while (i < size && j < other.size) {
                if (data[i] == other.data[j]) {
                    ++common;
                    ++union_size;
                    ++i; ++j;
                } else if (data[i] < other.data[j]) {
                    ++union_size;
                    ++i;
                } else {
                    ++union_size;
                    ++j;
                }
            }
            union_size += (size - i) + (other.size - j);
            return {common > 0, union_size};
        }
    };

    // 第一步：收集有效 LUT（跳过空指针和6输入LUT）
    struct Candidate {
        std::shared_ptr<Lut> lut;
        CompactInputs compact;
        int input_size;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(all_luts.size());

    for (auto& lut : all_luts) {
        if (!lut) continue;
        int sz = static_cast<int>(lut->getInputSize());
        if (sz == 6 || sz == 0) continue;
        candidates.emplace_back(Candidate{lut, CompactInputs(lut->getInput()), sz});
    }

    // 第二步：双重循环查找可合并对
    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> result;
    const size_t n = candidates.size();
    result.reserve(n); // 保守预留

    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            auto [has_common, union_size] = candidates[i].compact.mergeInfoWith(candidates[j].compact);
            if (has_common && union_size <= 5) {
                auto& lut1 = candidates[i].lut;
                auto& lut2 = candidates[j].lut;
                if (candidates[i].input_size <= candidates[j].input_size) {
                    result.emplace_back(lut1, lut2);
                } else {
                    result.emplace_back(lut2, lut1);
                }
            }
        }
    }

    return result;
}
std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>>
LutMerger::findMergeableLutsByContainment1(const LutSet& /*lut_set*/,
                                          std::vector<std::shared_ptr<Lut>>& all_luts) const {
    struct PreprocessedLut {
        std::shared_ptr<Lut> lut;
        std::vector<int> sorted_inputs; // 已排序、去重
        int size;
        const std::vector<bool>& tt;    // 引用 truth table，避免拷贝

        PreprocessedLut(std::shared_ptr<Lut> l)
            : lut(std::move(l))
            , sorted_inputs(this->lut->getInput())
            , size(static_cast<int>(sorted_inputs.size()))
            , tt(this->lut->getTruthTable()) {
            if (size > 0) {
                std::sort(sorted_inputs.begin(), sorted_inputs.end());
                auto last = std::unique(sorted_inputs.begin(), sorted_inputs.end());
                sorted_inputs.erase(last, sorted_inputs.end());
                size = static_cast<int>(sorted_inputs.size());
            }
        }
    };

    // Step 1: 预处理所有 LUT，跳过无效项
    std::vector<PreprocessedLut> valid_luts;
    valid_luts.reserve(all_luts.size());
    for (auto& lut : all_luts) {
        if (!lut || lut->getInputSize() == 0 || lut->getInputSize() > 6) continue;
        valid_luts.emplace_back(lut);
    }

    // 按输入数量分组，便于剪枝
    std::vector<std::vector<size_t>> buckets(7); // size 0~6
    for (size_t i = 0; i < valid_luts.size(); ++i) {
        int sz = valid_luts[i].size;
        if (sz >= 1 && sz <= 6) {
            buckets[sz].push_back(i);
        }
    }

    std::vector<std::pair<std::shared_ptr<Lut>, std::shared_ptr<Lut>>> result;

    // Step 2: 只比较 small_size < large_size 的对
    for (int small_sz = 1; small_sz <= 5; ++small_sz) {
        for (int large_sz = small_sz + 1; large_sz <= 6; ++large_sz) {
            for (size_t i_idx : buckets[small_sz]) {
                const auto& small = valid_luts[i_idx];
                for (size_t j_idx : buckets[large_sz]) {
                    const auto& large = valid_luts[j_idx];

                    // 快速判断：small.inputs 是否为 large.inputs 的子集？
                    bool is_subset = true;
                    size_t j = 0;
                    for (int input : small.sorted_inputs) {
                        while (j < large.sorted_inputs.size() && large.sorted_inputs[j] < input) ++j;
                        if (j >= large.sorted_inputs.size() || large.sorted_inputs[j] != input) {
                            is_subset = false;
                            break;
                        }
                    }
                    if (!is_subset) continue;

                    // 至少有一个公共输入（子集已保证全部公共）
                    // 现在检查是否存在 extra 输入的某个固定值使 truth table 匹配

                    // 找出 extra inputs 在 large 中的索引位置（用于 buildProjectedTruthTable）
                    std::vector<int> extra_indices;
                    std::vector<int> common_indices;
                    size_t li = 0;
                    for (size_t idx = 0; idx < large.lut->getInput().size(); ++idx) {
                        int input = large.lut->getInput()[idx];
                        // 注意：这里用原始顺序！因为 truth table 位序依赖原始输入顺序
                        // 所以不能用 sorted_inputs 来定位索引
                        // 改为：遍历 large 原始输入，判断是否在 small.sorted_inputs 中
                        if (std::binary_search(small.sorted_inputs.begin(), small.sorted_inputs.end(), input)) {
                            common_indices.push_back(static_cast<int>(idx));
                        } else {
                            extra_indices.push_back(static_cast<int>(idx));
                        }
                    }

                    // extra_inputs = large_size - small_size
                    int num_extra = static_cast<int>(extra_indices.size());
                    if (num_extra == 0) continue; // 不应发生

                    bool found_match = false;
                    // 尝试每个 extra input 作为“被固定的变量”
                    for (int fixed_pos = 0; fixed_pos < num_extra && !found_match; ++fixed_pos) {
                        for (int fixed_val = 0; fixed_val <= 1 && !found_match; ++fixed_val) {
                            // 构造 fixed_values: -1 表示自由，否则固定
                            std::vector<int> fixed_vals(num_extra, -1);
                            fixed_vals[fixed_pos] = fixed_val;

                            // 如果还有其他 extra inputs，需遍历所有组合
                            int num_free = num_extra - 1;
                            int total_comb = (num_free == 0) ? 1 : (1 << num_free);

                            bool all_match = true;
                            for (int comb = 0; comb < total_comb && all_match; ++comb) {
                                // 填充 free 变量
                                int free_idx = 0;
                                for (int k = 0; k < num_extra; ++k) {
                                    if (k == fixed_pos) continue;
                                    fixed_vals[k] = (comb >> (num_free - 1 - free_idx)) & 1;
                                    ++free_idx;
                                }

                                // 构建投影 truth table
                                std::vector<bool> projected_tt(1 << small.size, false);
                                int large_tt_size = 1 << large.size;
                                for (int large_input = 0; large_input < large_tt_size; ++large_input) {
                                    // 检查 extra inputs 是否匹配 fixed_vals
                                    bool match = true;
                                    for (int ei = 0; ei < num_extra; ++ei) {
                                        int bit = (large_input >> extra_indices[ei]) & 1;
                                        if (fixed_vals[ei] != -1 && bit != fixed_vals[ei]) {
                                            match = false;
                                            break;
                                        }
                                    }
                                    if (!match) continue;

                                    // 映射到 small input combination
                                    int small_input = 0;
                                    for (int ci = 0; ci < small.size; ++ci) {
                                        int bit = (large_input >> common_indices[ci]) & 1;
                                        small_input |= (bit << ci);
                                    }
                                    projected_tt[small_input] = large.tt[large_input];
                                }

                                // 比较 truth table
                                if (projected_tt != small.tt) {
                                    all_match = false;
                                }
                            }

                            if (all_match) {
                                found_match = true;
                            }
                        }
                    }

                    if (found_match) {
                        result.emplace_back(small.lut, large.lut);
                    }
                }
            }
        }
    }

    std::cout << "start to merge by method ONE" << std::endl;
    return result;
}

bool LutMerger::haveRelevantCommonInput(
    const std::shared_ptr<Lut>& lut1,
    const std::shared_ptr<Lut>& lut2) const {
    
    if (!lut1 || !lut2) return false;

    const auto& inputs1 = lut1->getInput();
    const auto& inputs2 = lut2->getInput();

    // 快速路径：任一无输入 → 无公共相关输入
    if (inputs1.empty() || inputs2.empty()) return false;

    // 构建 lut2 的信号ID到索引的映射（用于快速定位）
    std::unordered_map<int, size_t> sig_to_idx2;
    for (size_t i = 0; i < inputs2.size(); ++i) {
        // 只记录非负信号（假设负数为常量）
        if (inputs2[i] >= 0) {
            // 若有重复信号，保留第一个（通常不会有重复）
            sig_to_idx2.try_emplace(inputs2[i], i);
        }
    }

    // 遍历 lut1 的每个输入
    for (size_t i1 = 0; i1 < inputs1.size(); ++i1) {
        int sig_id = inputs1[i1];

        // 跳过常量信号（假设负数表示常量）
        if (sig_id < 0) continue;

        // 检查是否在 lut2 中存在
        auto it = sig_to_idx2.find(sig_id);
        if (it != sig_to_idx2.end()) {
            size_t i2 = it->second;

            // 检查该信号在两个 LUT 中是否都“功能相关”
            if (lut1->isInputRelevant(i1) && lut2->isInputRelevant(i2)) {
                return true;
            }
        }
    }

    return false;
}