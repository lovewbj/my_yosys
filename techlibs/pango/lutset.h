#pragma once

#include "lut.h"

#include <string>
#include <vector>
#include <map>
#include <memory>

class LutSet
{
private:
    std::map< std::string, std::vector<std::shared_ptr<Lut>> > lut_map;

public:
    void add_lut(const std::string& lut_type, std::shared_ptr<Lut> lut) { lut_map[lut_type].push_back(lut); }

    // void remove_lut(const std::string& lut_type, Lut* lut_to_remove) {
    //     std::cout << "remove " << lut_to_remove->getName() << std::endl;
    //     auto it = lut_map.find(lut_type);
    //     if (it == lut_map.end()) {
    //         std::cout << "No such type of lut in lutset" << std::endl;
    //     }
        
    //     auto& luts = it->second;
    //     auto lut_it = std::find(luts.begin(), luts.end(), lut_to_remove);
    //     if (lut_it == luts.end()) {
    //         std::cout << "No such lut in lutset" << std::endl;
    //     }
    //     delete *lut_it;
    //     luts.erase(lut_it);
    //     if (luts.empty()) {
    //         lut_map.erase(it);
    //     }
    //     std::cout << "Success to remove "<< std::endl;
    // }

    // 返回true表示成功删除，调用者负责置空指针
    // bool remove_lut(const std::string& lut_type, Lut* lut_to_remove) {
    //     if (!lut_to_remove) return false;
        
    //     std::string name_backup = lut_to_remove->getName();
    //     std::cout << "remove " << name_backup << std::endl;
        
    //     auto it = lut_map.find(lut_type);
    //     if (it == lut_map.end()) {
    //         std::cout << "No such type of lut in lutset" << std::endl;
    //         return false;
    //     }
        
    //     auto& luts = it->second;
    //     auto lut_it = std::find(luts.begin(), luts.end(), lut_to_remove);
    //     if (lut_it == luts.end()) {
    //         std::cout << "No such lut in lutset" << std::endl;
    //         return false;
    //     }
        
    //     delete *lut_it;
    //     luts.erase(lut_it);
        
    //     if (luts.empty()) {
    //         lut_map.erase(it);
    //     }
        
    //     std::cout << "Success to remove " << name_backup << std::endl;
    //     return true;  // 调用者看到true后应该置空指针
    // }

    void remove_lut(const std::string& lut_type, std::shared_ptr<Lut> lut_to_remove) {
        if (!lut_to_remove) {
            std::cout << "Error: null pointer provided" << std::endl;
            return;
        }
        
        
        auto it = lut_map.find(lut_type);
        if (it == lut_map.end()) {
            std::cout << "No such type of lut in lutset" << std::endl;
            return;
        }
        
        auto& luts = it->second;
        auto lut_it = std::find(luts.begin(), luts.end(), lut_to_remove);
        if (lut_it == luts.end()) {
            std::cout << "No such lut in lutset" << std::endl;
            return;
        }
        
        // 不需要手动删除，智能指针会自动管理
        luts.erase(lut_it);
        
        if (luts.empty()) {
            lut_map.erase(it);
        }
        
    }

    //find specified lut set
    const std::vector< std::shared_ptr<Lut> >& get_luts(const std::string& lut_type) const {
        static const std::vector< std::shared_ptr<Lut> > empty;
        auto it = lut_map.find(lut_type);
        if (it != lut_map.end()) {
            return it->second;
        }
        return empty;
    }

    const std::map<std::string, std::vector<std::shared_ptr<Lut>>>& get_lut_map() const {
        return lut_map;
    }

    
    LutSet(){};
    ~LutSet(){};
};