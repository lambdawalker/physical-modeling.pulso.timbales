// SPDX-License-Identifier: MIT
#pragma once
#include "Execution.hpp"
#include <filesystem>
#include <fstream>
namespace chispa::execution {
// Canonical standalone storage is separate from the released legacy map. A
// truncated or invalid file cannot partially change the current performance.
struct Storage {
 std::filesystem::path file;
 template<class Write>static bool read(std::istream& in,Write write){
  std::string signature;int version=0,count=0;
  if(!(in>>signature>>version>>count)||signature!="CHISPA_EXECUTION"||version!=2||count!=end-first)return false;
  std::array<float,end-first> staged{};
  for(int n=0;n<count;n++)if(!(in>>staged[n])||!std::isfinite(staged[n])||clean(first+n,staged[n])!=staged[n])return false;
  std::string trailing;if(in>>trailing)return false;
  for(int n=0;n<count;n++)write(first+n,staged[n]);
  return true;
 }
 template<class Get>static bool write(std::ostream& out,Get get){
  out<<"CHISPA_EXECUTION 2 "<<end-first<<'\n';
  for(int id=first;id<end;id++)out<<get(id)<<'\n';
  return bool(out);
 }
 template<class Write>bool load(const char* folder,Write put){
  if(!folder)return false;
  file=std::filesystem::path(folder)/"execution-v2.txt";
  std::ifstream in(file);return in&&read(in,put);
 }
 template<class Get>bool save(Get get)const{
  if(file.empty())return true;
  auto temporary=file;temporary+=".tmp";
  std::ofstream out(temporary);if(!out||!write(out,get))return false;out.close();if(!out)return false;
  std::error_code error;std::filesystem::rename(temporary,file,error);return !error;
 }
};
}
