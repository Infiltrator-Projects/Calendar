// SPDX-License-Identifier: GPL-3.0-or-later
#include "record.hpp"
#include <algorithm>
#include <regex>
using namespace records;
int main(int argc,char **argv) try {
    require(argc==3,"Expected the reviewed baseline and a comparison mode");
    auto config=load(argv[1]);
    const auto &repo=config.at("repository").line();
    const auto &ref=config.at("ref").line();
    const auto &base=config.at("commit").line();
    const auto &paths=config.at("paths").array();
    const std::regex sha("[0-9a-f]{40}");
    require(std::regex_match(repo,std::regex("[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+")) &&
            std::regex_match(ref,std::regex("[A-Za-z0-9_.-]+")) && std::regex_match(base,sha) &&
            !paths.empty(),"Invalid Cinnamon baseline");
    for (auto &entry:paths) entry.line();
    const string mode=argv[2];
    if (mode=="baseline") std::cout << repo << '\t' << ref << '\t' << base << '\n';
    else if (mode=="branch") {
        const string latest=load().at("commit").at("sha").line();
        require(std::regex_match(latest,sha),"Invalid branch response");
        std::cout << latest << '\n';
    } else if (mode=="compare") {
        auto response=load();
        const auto &files=response.at("files").array();
        require(files.size()<300,"Truncated comparison");
        std::vector<string> changed;
        for (auto &file:files) {
            auto &name=file.at("filename").line();
            for (auto &watched:paths)
                if (name.compare(0,watched.text().size(),watched.text())==0) {
                    changed.push_back(name);
                    break;
                }
        }
        std::sort(changed.begin(),changed.end());
        for (auto &name:changed) std::cout << name << '\n';
    } else throw std::runtime_error("Unknown comparison mode");
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
