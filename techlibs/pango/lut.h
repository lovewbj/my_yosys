#pragma once

#include <string>
#include <vector>
#include <iostream>

#include "kernel/rtlil.h"  // Yosys RTLILͷ�ļ�

USING_YOSYS_NAMESPACE  // ʹ��Yosys�����ռ�

class Lut
{
private:
    std::string type;
    std::string name;
    std::vector<bool> truth_table;  // ��Ϊvector<bool>�洢��ֵ��
    std::vector<int> input;
    std::vector<int> output;
    RTLIL::Cell* yosys_cell_ptr;  // ֱ�Ӵ洢Yosys Cellָ��

public:
    // Ĭ�Ϲ��캯��
    Lut() : type(""), name("") {}

    // �������Ĺ��캯��
    Lut(const std::string& t, const std::string& n,
        const std::vector<bool>& tt = {},
        const std::vector<int>& in = {}, const std::vector<int>& out = {})
        : type(t), name(n), truth_table(tt), input(in), output(out), yosys_cell_ptr(nullptr) {}

    // ��ȡ������ type
    std::string getType() const { return type; }
    void setType(const std::string& t) { this->type = t; }

    // ��ȡ������ name
    std::string getName() const { return name; }
    void setName(const std::string& n) { name = n; }

    // ��ȡ������ truth_table
    std::vector<bool> getTruthTable() const { return truth_table; }
    void setTruthTable(const std::vector<bool>& tt) { truth_table = tt; }

    bool setTruthTableFromString(const std::string& value_str) {
        // �������Ʊ�ʶ��
        std::string clean_value = value_str;
        int base = 10; // Ĭ��ʮ����
        int bits_per_digit = 1; // ÿ���ַ���ʾ��λ��

        // ���Ҳ�����ǰ׺
        size_t quote_pos = clean_value.find("'");
        if (quote_pos != std::string::npos && quote_pos + 1 < clean_value.length()) {
            char base_char = clean_value[quote_pos + 1];

            switch (base_char) {
            case 'b': case 'B':
                base = 2;
                bits_per_digit = 1;
                break;
            case 'o': case 'O':
                base = 8;
                bits_per_digit = 3;
                break;
            case 'd': case 'D':
                base = 10;
                bits_per_digit = 1; // ʵ�ʰ�λ����
                break;
            case 'h': case 'H':
                base = 16;
                bits_per_digit = 4;
                break;
            default:
                // ���û����ȷָ�����ƣ�Ĭ��Ϊʮ����
                base = 10;
                bits_per_digit = 1;
                // ����λ�ã���Ϊ���ֽ����ڵ����ź�
                quote_pos--;
                break;
            }

            // ��ȡ����ֵ���֣��Ƴ�λ���ͽ���ǰ׺��
            clean_value = clean_value.substr(quote_pos + 2);
        }

        // �Ƴ���ֵ�е��»��ߣ��ָ�����
        clean_value.erase(std::remove(clean_value.begin(), clean_value.end(), '_'), clean_value.end());

        truth_table.clear();

        // ���ݲ�ͬ�Ľ��ƽ��д���
        switch (base) {
        case 2:  // ������
            return parseBinary(clean_value);
        case 8:  // �˽���
            return parseOctal(clean_value);
        case 10: // ʮ����
            return parseDecimal(clean_value);
        case 16: // ʮ������
            return parseHexadecimal(clean_value);
        default:
            return false;
        }
    }

    bool parseBinary(const std::string& binary_str) {
        truth_table.clear();

        // �����λ�����λ����ÿ���������ַ�
        for (auto it = binary_str.rbegin(); it != binary_str.rend(); ++it) {
            char c = *it;
            if (c == '0') {
                truth_table.push_back(0);
            }
            else if (c == '1') {
                truth_table.push_back(1);
            }
            else {
                return false; // ��Ч�ַ�
            }
        }

        // ��ת˳��ʹ���λ��vector��ǰ��
        std::reverse(truth_table.begin(), truth_table.end());
        return true;
    }

    bool parseOctal(const std::string& octal_str) {
        truth_table.clear();

        // �����λ�����λ����ÿ���˽����ַ�
        for (auto it = octal_str.rbegin(); it != octal_str.rend(); ++it) {
            char c = *it;
            int value;
            if (c >= '0' && c <= '7') {
                value = c - '0';
            }
            else {
                return false; // ��Ч�ַ�
            }

            // ��ÿ���˽���λת��Ϊ3��������λ
            for (int i = 0; i < 3; i++) {
                truth_table.push_back((value >> i) & 1);
            }
        }

        // ��ת˳��ʹ���λ��vector��ǰ��
        std::reverse(truth_table.begin(), truth_table.end());
        return true;
    }

    bool parseDecimal(const std::string& decimal_str) {
        try {
            // ���ַ���ת��Ϊ����
            unsigned long long value = std::stoull(decimal_str, nullptr, 10);

            truth_table.clear();

            // ������Ҫ��λ�����ҵ���С��2���ݴη���
            if (value == 0) {
                truth_table.push_back(0);
                return true;
            }

            // ��ʮ������ת��Ϊ������
            unsigned long long temp = value;
            while (temp > 0) {
                truth_table.push_back(temp & 1);
                temp >>= 1;
            }

            // ��ת˳��ʹ���λ��ǰ
            std::reverse(truth_table.begin(), truth_table.end());
            return true;
        }
        catch (const std::exception& e) {
            return false; // ת��ʧ��
        }
    }

    bool parseHexadecimal(const std::string& hex_str) {
        truth_table.clear();

        // �����λ�����λ����ÿ��ʮ�������ַ�
        for (auto it = hex_str.rbegin(); it != hex_str.rend(); ++it) {
            char c = *it;
            int value;
            if (c >= '0' && c <= '9') {
                value = c - '0';
            }
            else if (c >= 'a' && c <= 'f') {
                value = c - 'a' + 10;
            }
            else if (c >= 'A' && c <= 'F') {
                value = c - 'A' + 10;
            }
            else {
                return false; // ��Ч�ַ�
            }

            // ��ÿ��ʮ������λת��Ϊ4��������λ
            for (int i = 0; i < 4; i++) {
                truth_table.push_back((value >> i) & 1);
            }
        }

        // ��ת˳��ʹ���λ��vector��ǰ��
        std::reverse(truth_table.begin(), truth_table.end());
        return true;
    }

    // ��ȡ��ֵ����С
    size_t getTruthTableSize() const { return truth_table.size(); }

    // ��ȡ������ input
    std::vector<int> getInput() const { return input; }
    void setInput(const std::vector<int>& in) { input = in; }

    // ��ȡ������ output
    std::vector<int> getOutput() const { return output; }
    void setOutput(const std::vector<int>& out) { output = out; }

    // ���ӵ�������ֵ
    void addInput(int value) { input.push_back(value); }

    // ���ӵ������ֵ
    void addOutput(int value) { output.push_back(value); }

    // �����������
    void clearInput() { input.clear(); }

    // ����������
    void clearOutput() { output.clear(); }

    // ��ȡ�����С
    size_t getInputSize() const { return input.size(); }

    // ��ȡ�����С
    size_t getOutputSize() const { return output.size(); }

    // Yosys Cellָ�����
    void setYosysCell(RTLIL::Cell* cell) { yosys_cell_ptr = cell; }
    RTLIL::Cell* getYosysCell() const { return yosys_cell_ptr; }

    // ��ӡ��ֵ���������ã�
    void printTruthTable() const {
        std::cout << "Truth table for " << name << " (" << truth_table.size() << " bits): ";
        for (bool bit : truth_table) {
            std::cout << (bit ? '1' : '0');
        }
        std::cout << std::endl;
    }
    // �ϲ���ص��º���
    bool isGroundedInput(int input_id) const { return input_id == -1; }
    bool isVccInput(int input_id) const { return input_id == -2; }

    
    bool isInputRelevant(size_t input_pos) const {
        // input_pos 是 input 向量中的索引（0 ~ input.size()-1）
        if (input_pos >= input.size()) return false;

        int signal_id = input[input_pos];
        // 常量输入永远不相关
        if (signal_id == -1 || signal_id == -2) {
            return false;
        }

        size_t num_inputs = input.size();
        size_t table_size = truth_table.size();

        // 真值表大小应为 2^num_inputs
        if (table_size != (1ULL << num_inputs)) {
            // 格式错误，保守认为相关？或报错？
            // 这里我们保守返回 true（避免漏合并），或可 log_warning
            return true;
        }

        // cofactor 比较：检查输入 input_pos 是否影响输出
        for (size_t idx = 0; idx < table_size; idx++) {
            size_t flipped_idx = idx ^ (1ULL << input_pos);
            if (truth_table[idx] != truth_table[flipped_idx]) {
                return true; // 找到一次不同，说明相关
            }
        }
        return false; // 全部相同，无关输入
    }
};