#pragma once
#include <array>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
struct ExplorerCheckpoint {std::string code;unsigned difficulty=0,weapon=0,finished=0;std::array<unsigned char,50> inventory{};bool randomised=false,nightmare=false;std::uint32_t seed=0;unsigned start=0,shuffle=15;};   // a Randomised campaign adds a "randomised <seed>" line
inline std::optional<ExplorerCheckpoint> explorerReadCheckpoint(const std::filesystem::path& path){
 std::ifstream file(path);std::string magic;unsigned version=0;ExplorerCheckpoint save;
 if(!(file>>magic>>version>>save.code>>save.difficulty>>save.weapon>>save.finished)||magic!="TRILOGY_NATIVE_PROGRESS"||version!=2||save.code.size()!=3||save.code.find_first_not_of("0123456789")!=std::string::npos||save.difficulty>2||save.weapon>4||save.finished>1)return {};
 for(auto& byte:save.inventory){unsigned value=256;if(!(file>>value)||value>255)return {};byte=static_cast<unsigned char>(value);}std::string word;unsigned long long value=0;while(file>>word>>value){if(word=="randomised"&&value&&value<=0xffffffffull){save.randomised=true;save.seed=std::uint32_t(value);}else if(word=="start"&&value<35)save.start=unsigned(value);else if(word=="shuffle"&&value<512)save.shuffle=unsigned(value);else if(word=="nightmare")save.nightmare=value==1&&save.difficulty==2;}return save;
}
