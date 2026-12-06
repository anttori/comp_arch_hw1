// 046267 Computer Architecture - HW #1
// This file should hold your implementation of the predictor simulator

#include "bp_api.h"
#include <cstdint>

#define TARGET_BITS 30         


enum FsmState { SNT = 0, WNT = 1, WT = 2, ST = 3 };
enum ShareType { NOT_USING_SHARE = 0, USING_SHARE_LSB = 1, USING_SHARE_MID = 2 };

struct BTBEntry {
    bool     valid   = false;   // is there a branch in this entry
    uint32_t tag     = 0;       // tag bits of the pc
    uint32_t target  = 0;       // last computed target address
    uint8_t  history = 0;       // local history (used only with local history)

    vector<FsmState> localTable; // Local FSM history table for this branch
};

class BranchPredictor
{
public:
    BranchPredictor(unsigned btbSize, unsigned historySize, unsigned tagSize,
                    unsigned fsmState, bool isGlobalHist, bool isGlobalTable,
                    int shareType){
                        this->btbSize = btbSize;
                        this->historySize = historySize;
                        this->tagSize = tagSize;
                        this->fsmDefault = fsmState;
                        this->isGlobalHist = isGlobalHist;
                        this->isGlobalTable = isGlobalTable;
                        this->shareType = shareType;
                    }


    void update(uint32_t pc, uint32_t targetPc, bool taken, uint32_t pred_dst);
    SIM_stats getStats();

private:
    /* --- configuration --- */
    unsigned btbSize;
    unsigned historySize;
    unsigned tagSize;
    unsigned fsmDefault;
    bool isGlobalHist;
    bool isGlobalTable;
    int shareType;

    /* --- state --- */
    vector<BTBEntry> btb;                // Local history for each branch
    uint8_t globalHistory;               // Global history for all branches

    vector<FsmState> globalTable;         // Global FSM history table 
    

    /* --- statistics --- */
    SIM_stats stats;


} static BTBPredictor *bp = nullptr;


int BP_init(unsigned btbSize, unsigned historySize, unsigned tagSize, unsigned fsmState,
            bool isGlobalHist, bool isGlobalTable, int Shared)
{
    bp = new BranchPredictor(btbSize, historySize, tagSize, fsmState, isGlobalHist, isGlobalTable, Shared);
    return -1;
}

bool BP_predict(uint32_t pc, uint32_t *dst)
{
    return false;
}

void BP_update(uint32_t pc, uint32_t targetPc, bool taken, uint32_t pred_dst)
{
}

void BP_GetStats(SIM_stats *curStats)
{
}
