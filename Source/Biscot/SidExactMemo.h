#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <cstddef>
namespace biscot {
template<std::size_t N> inline bool sidExactKeys(const std::array<double,N>& a,const std::array<double,N>& b) noexcept {
 for(std::size_t i=0;i<N;++i)if(std::bit_cast<std::uint64_t>(a[i])!=std::bit_cast<std::uint64_t>(b[i]))return false;
 return true;
}
template<class Result,std::size_t N> struct SidExactMemo {
 std::array<double,N> key{};Result result{};bool valid=false;
 template<class Compute> const Result& get(const std::array<double,N>& k,Compute&& compute) noexcept {
  if(!valid||!sidExactKeys(key,k)){result=compute();key=k;valid=true;}return result;
 }
};
// Cache the original Hz-to-phase division together with its frequency.
// Keys are the effective pitch and current sample rate, not block snapshots.
using SidLiveTuningMemo=SidExactMemo<std::array<double,2>,2>;
template<class ComputeHz> inline const std::array<double,2>& sidLiveTuning(
 SidLiveTuningMemo& memo,double pitch,double rate,ComputeHz&& computeHz) noexcept {
 return memo.get({pitch,rate},[&]{const double hz=computeHz();return std::array<double,2>{hz,hz/rate};});
}

}
