#pragma once
#include <array>
#include <cstdint>
#include <set>
#include <string_view>

// Session-owned rules for the four chapters with confirmed unlock conditions.
class FVTBookState {
public:
    using RequestId = std::array<std::uint32_t,4>;
    enum class Outcome { Other, Partial, Full };
    struct Rule {
        std::string_view Part;
        unsigned Reagent, Threshold;
        int Word;
        std::string_view Vision;
    };
    inline static constexpr Rule Rules[] = {
#include "VTBookRules.inl"
    };

    struct Observation {
        std::string_view Part, Visit, Symptom, Domain, Condition, Property;
        unsigned Mask;
    };
    inline static constexpr Observation Observations[] = {
#include "VTBookObservations.inl"
    };

    // The inspection supplies confirmed findings, never just the clicked tab.
    bool ConfirmInspection(std::string_view visit, std::string_view symptom, std::string_view domain) {
        if(visit.empty()) return false;
        bool changed=false;
        for(const auto& row:Observations) {
            if(row.Visit!=visit) continue;
            if((!symptom.empty() && row.Symptom==symptom) ||
               (!domain.empty() && row.Domain==domain))
                changed |= Revealed.insert(row.Part).second;
        }
        return changed;
    }

    // Property is the specific effect identified by the treatment resolver.
    bool ConfirmProperty(unsigned mask, std::string_view condition, std::string_view property,
                         Outcome outcome, bool probe) {
        if(probe || outcome==Outcome::Other || property.empty()) return false;
        for(const auto& row:Observations)
            if(row.Mask==mask && row.Condition==condition && row.Property==property)
                return Revealed.insert(row.Part).second;
        return false;
    }

    void Reset() { *this = FVTBookState{}; }

    bool ReceiveVision(std::string_view id) {
        if(id.empty()) return false;
        for(const auto& r:Rules)
            if(r.Vision==id) return Visions.insert(r.Vision).second;
        return false;
    }

    // Only call for committed results of this run. Return newly revealed masks.
    unsigned Apply(RequestId id, unsigned mixture, unsigned useful, Outcome outcome, bool probe) {
        if(id==RequestId{} || probe || outcome==Outcome::Other || !useful ||
           (useful & ~mixture) || (mixture & ~31u) || !Processed.insert(id).second) return 0;
        unsigned opened=0;
        for(const auto& r:Rules) {
            if(!(r.Reagent & useful)) continue;
            auto& count=Counts[r.Reagent];
            if(count<r.Threshold && ++count==r.Threshold) opened|=r.Reagent;
        }
        return opened;
    }

    template<class WordLookup>
    bool Visible(std::string_view part, WordLookup hasWord) const {
        if(Revealed.count(part)) return true;
        for(const auto& r:Rules) {
            if(r.Part!=part) continue;
            if(r.Word>=0) return hasWord(r.Word);
            if(!r.Vision.empty()) return Visions.count(r.Vision)>0;
            return Counts[r.Reagent]>=r.Threshold;
        }
        return false;
    }
private:
    std::array<unsigned,32> Counts{};
    std::set<RequestId> Processed;
    std::set<std::string_view> Revealed;
    std::set<std::string_view> Visions;
};
