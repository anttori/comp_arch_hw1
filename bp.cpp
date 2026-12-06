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

    vector<FsmState> localFsmTable;     // Local FSM history table for this branch
};

class BranchPredictor
{
public:
    BranchPredictor(unsigned btbSize, unsigned historySize, unsigned tagSize,
                    unsigned fsmState, bool isGlobalHist, bool isGlobalFSMTable,
                    int shareType){
                        this->btbSize = btbSize;
                        this->historySize = historySize;
                        this->tagSize = tagSize;
                        this->fsmDefault = fsmState;
                        this->isGlobalHist = isGlobalHist;
                        this->isGlobalFSMTable = isGlobalFSMTable;
                        this->shareType = static_cast<ShareType>(shareType);
                        //init stats 
                        stats.br_num    = 0;
                        stats.flush_num = 0;
                        stats.size
                        //a mask for flushing old history
                        historyMask = (1 << historySize) - 1;

                        // init btb with deault entries
                        BTBEntry defaultEntry;
                        if(!isGlobalFSMTable) defaultEntry.localFsmTable.resize(1 << historySize, static_cast<FsmState>(fsmState));
                        else defaultEntry.localFsmTable = vector<FsmState>();

                        btb.resize(btbSize, defaultEntry);
                            
                        // init empty global history
                        globalHistory = 0;

                        // init global FSM table if using global table
                        if(isGlobalFSMTable) globalFSMTable.resize(1 << historySize, static_cast<FsmState>(fsmState));
                        else globalFSMTable = vector<FsmState>();
                        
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
    bool isGlobalFSMTable;
    ShareType shareType;

    uint8_t historyMask;
    
    /* --- state --- */
    vector<BTBEntry> btb;                // Local history for each branch
    uint8_t globalHistory;               // Global history for all branches

    vector<FsmState> globalFSMTable;         // Global FSM history table 
    

    /* --- statistics --- */
    SIM_stats stats;
    
    //helper function
    uint8_t&  getHistory(uint32_t pc);
    uint32_t  getIndex(uint32_t pc) const;
    unsigned calcSize() const;

    //calude 
} static BTBPredictor *bp = nullptr;

//-------------------------------------HELPER FUNCTIONS-----------------------------

bool BranchPredictor::predict(uint32_t pc, uint32_t *dst)
{
    BTBEntry& entry = btb[getIndex(pc)];
    if (!entry.valid || entry.tag != getTag(pc)) {  // Miss
        *dst = pc + 4;
        return false;
    }

    uint8_t history = getHistory();
    FsmState* fsmState = getFsmState(history, pc);
  
    if(*fsmState > 1) {
        return true;
        *dst = *getTarget(pc);
    }

    //weakly not taken and not taken
    *dst = pc + 4;
    return false;
}

uint8_t* BranchPredictor::getHistoryPointer(uint32_t pc){
    if(isGlobalHist){
        return &globalHistory;
    }
    uint32_t index = getIndex(pc);
    if(btb[index].valid && btb[index].tag == getTag(pc)){
         return &btb[index].history;
    }
    return nullptr;
       
}

uint8_t BranchPredictor::getHistory(uint32_t pc){
    return *getHistoryPointer(pc) & historyMask;
}

uint8_t BranchPredictor::setHistory(uint32_t pc, uint8_t newHistory){
    uint8_t* historyPtr = getHistoryPointer(pc);
    *historyPtr = newHistory & historyMask;
    return *historyPtr;
}

uint32_t BranchPredictor::getIndex(uint32_t pc){
    return (pc>>2)& (btbSize-1);//מתעלמים מהביטים התחתונים, גודל טבלת הקפיצה הוא חזקה של 2 של כמות הביטים באינדקס 
}

uint32_t BranchPredictor::getTag(uint32_t pc) const
{
    uint32_t tagMask = (1 << tagSize) - 1;//מספר שכולו אחדים באורך הטג
    return (pc >> (2 + indexBits)) & tagMask;//מורידים את הביטים ההתחתיםם שכוללים גם יתירות של שני ביטים וגם את ביטי האינדקס ואז משתמשים במסכה
}

uint32_t* BranchPredictor::getTarget(uint32_t pc) const
{
    return &btb[getIndex(pc)]->target;
}

FsmState* BranchPredictor::getFsmState(uint8_t history, uint32_t pc) {
    if(!isGlobalFSMTable) {
        return & btb[getIndex(pc)]->localFsmTable[history];
    } else {
        switch(shareType){
            case ShareType::USING_SHARE_LSB:
                return &globalFSMTable[((pc >> 2) & historyMask) ^ history];
                
            case ShareType::USING_SHARE_MID:
                return &globalFSMTable[((pc >> 16) & historyMask) ^ history];
                
            case ShareType::NOT_USING_SHARE:
            default:
                return &globalFSMTable[history];
        }
    }
}

void BranchPredictor::update(uint32_t pc, uint32_t targetPc, bool taken, uint32_t pred_dst) {
    uint32_t index = getIndex(pc);
    uint32_t tag = getTag(pc);

    BTBEntry& entry = btb[index];
    if (!entry.valid || entry.tag != tag) {  // Collision or miss 
        entry.valid = true;
        entry.tag = tag;
        
        // Reset histoty if history is local
        if(!isGlobalHist) entry.history = 0;
    
        // Reset FSM state if FSM table is local
        if(!isGlobalFSMTable) {
            for(int i = 0; i < (1 << historyBits); i++) {
                entry.localFsmTable[i] = fsmDefault;
            }
        }
    }

    entry.target = targetPc;
    
    uint8_t history = getHistory(pc);
    FsmState* fsmState = getFsmState(history, pc);

    int nextFsmVal = static_cast<int>(*fsmState);
    if(taken) {
        nextFsmVal += 1;
        if(nextFsmVal > 3) nextFsmVal = 3;
        *fsmState = static_cast<FsmState>(nextFsmVal);
    } else {
        nextFsmVal -= 1;
        if(nextFsmVal < 0) nextFsmVal = 0;
        *fsmState = static_cast<FsmState>(nextFsmVal);
    }

    setHistory(pc, (history << 1) | (taken ? 1 : 0));

    uint32_t actualDst = taken ? targetPc : (pc + 4);

    stats.br_num++;
    stats.flush_num += (actualDst != pred_dst);
}

void BranchPredictor::getStats(SIM_stats *curStats){
     stats.size = calcSize();   // all fields are surely set by now
    return stats;
}
unsigned BranchPredictor::calcSize() {
    int fsm = 1<<(historySize + 1) * (isGlobalFSMTable ? 1 : btbSize);
    int histsize = historySize * (isGlobalHist ? 1 : btbSize);
    return fsm + histsize + (tagSize + 1 + 32)*btbSize;
}

//------------------------------TO DO FUNCTIONS-----------------------------

int BP_init(unsigned btbSize, unsigned historySize, unsigned tagSize, unsigned fsmState,
            bool isGlobalHist, bool isGlobalFSMTable, int Shared)
{
    bp = new BranchPredictor(btbSize, historySize, tagSize, fsmState, isGlobalHist, isGlobalFSMTable, Shared);

    if(bp == nullptr) return -1;

    return 0;
}

bool BP_predict(uint32_t pc, uint32_t *dst)
{
    return bp->predict(pc, dst); 
}

void BP_update(uint32_t pc, uint32_t targetPc, bool taken, uint32_t pred_dst)
{
    bp->update(pc, targetPc, taken, pred_dst);
}

void BP_GetStats(SIM_stats *curStats)
{
    *curStats = bp->getStats();
}
