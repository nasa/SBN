/************************************************************************
 * NASA Docket No. GSC-19,200-1, and identified as "cFS Draco"
 *
 * Copyright (c) 2023 United States Government as represented by the
 * Administrator of the National Aeronautics and Space Administration.
 * All Rights Reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License. You may obtain
 * a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 ************************************************************************/

#include "sbn_coveragetest_common.h"
#include "sbn_error.h"
#include "sbn_worker.h"
#include "sbn_module.h"

SBN_ModuleBindingEntry_t UT_SBN_MODULE_BINDINGS[SBN_MISSION_MAX_MOD_CNT] = {
    { NULL, NULL, NULL }
};

const SBN_ModuleBindingEntry_t *SBN_MODULE_BINDINGS = UT_SBN_MODULE_BINDINGS;

int32 UT_CheckEvent_Hook(void                   *UserObj,
                         int32                   StubRetcode,
                         uint32                  CallCount,
                         const UT_StubContext_t *Context,
                         va_list                 va)
{
    UT_CheckEvent_t *State = UserObj;
    char             TestText[CFE_MISSION_EVS_MAX_MESSAGE_LENGTH];
    uint16           EventId;
    const char      *Spec;

    /*
     * The CFE_EVS_SendEvent stub passes the EventID as the
     * first context argument.
     */
    if (Context->ArgCount > 0)
    {
        EventId = UT_Hook_GetArgValueByName(Context, "EventID", uint16);
        if (EventId == State->ExpectedEvent)
        {
            /*
             * Example of how to validate the full argument set.
             * If reference text was supplied, also check against this.
             *
             * NOTE: While this can be done, use with discretion - This isn't really
             * verifying that the FSW code unit generated the correct event text,
             * rather it is validating what the system snprintf() library function
             * produces when passed the format string and args.
             *
             * __This derived string is not an actual output of the unit under test__
             */
            if (State->ExpectedText != NULL)
            {
                Spec = UT_Hook_GetArgValueByName(Context, "Spec", const char *);
                if (Spec != NULL)
                {
                    vsnprintf(TestText, sizeof(TestText), Spec, va);
                    if (strncmp(TestText, State->ExpectedText, strlen(State->ExpectedText)) == 0)
                    {
                        ++State->MatchCount;
                    }
                }
            }
            else
            {
                ++State->MatchCount;
            }
        }
    }

    return 0;
}

UT_CheckEvent_t EventTest;

void UT_CheckEvent_Setup(uint16 ExpectedEvent, const char *ExpectedText)
{
    memset(&EventTest, 0, sizeof(EventTest));
    EventTest.ExpectedEvent = ExpectedEvent;
    EventTest.ExpectedText  = ExpectedText;
    UT_SetVaHookFunction(UT_KEY(CFE_EVS_SendEvent), UT_CheckEvent_Hook, &EventTest);
}

void UT_SBN_AddProtoConfEntry(SBN_ConfTbl_t *Tbl, uint8 Pos, const char *Proto)
{
    SBN_Module_Entry_t *ModEnt = &Tbl->ProtocolModules[Pos];

    strncpy(ModEnt->Name, Proto, sizeof(ModEnt->Name));
    snprintf(ModEnt->LibSymbol, sizeof(ModEnt->LibSymbol), "SBN_%s_Ops", Proto);
    snprintf(ModEnt->LibFileName, sizeof(ModEnt->LibFileName), "sbn_%s.so", Proto);
    ModEnt->BaseEID = 2000 + (100 + Pos);

    if (Tbl->ProtocolCnt <= Pos)
    {
        Tbl->ProtocolCnt = 1 + Pos;
    }
}

void UT_SBN_AddFilterConfEntry(SBN_ConfTbl_t *Tbl, uint8 Pos, const char *Filt)
{
    SBN_Module_Entry_t *FiltEnt = &Tbl->FilterModules[Pos];

    strncpy(FiltEnt->Name, Filt, sizeof(FiltEnt->Name));
    snprintf(FiltEnt->LibSymbol, sizeof(FiltEnt->LibSymbol), "SBN_%s_Ops", Filt);
    snprintf(FiltEnt->LibFileName, sizeof(FiltEnt->LibFileName), "sbn_%s.so", Filt);
    FiltEnt->BaseEID = 1000 + (100 * Pos);

    if (Tbl->FilterCnt <= Pos)
    {
        Tbl->FilterCnt = 1 + Pos;
    }
}

void UT_SBN_AddPeerConfEntry(SBN_ConfTbl_t *Tbl, uint8 Pos, uint8 Net, const char *Proto, const char *Filt)
{
    SBN_Peer_Entry_t *PeerEnt = &Tbl->Peers[Pos];

    PeerEnt->ProcessorID  = SBN_UT_LOCAL_PROCESSOR_ID + Pos;
    PeerEnt->SpacecraftID = SBN_UT_SPACECRAFT_ID;
    PeerEnt->NetNum       = Net;
    if (Proto != NULL)
    {
        strncpy(PeerEnt->ProtocolName, Proto, sizeof(PeerEnt->ProtocolName));
    }
    if (Filt != NULL)
    {
        strncpy(PeerEnt->Filters[0], Filt, sizeof(PeerEnt->Filters[0]));
    }
    snprintf((char *)PeerEnt->Address, sizeof(PeerEnt->Address), "127.0.0.1:%04u", (unsigned int)Pos + 3000);
    PeerEnt->TaskFlags = 0;

    if (Tbl->PeerCnt <= Pos)
    {
        Tbl->PeerCnt = 1 + Pos;
    }
}

void UT_SBN_SetupModuleBinding(const char *Name, void *IfOps)
{
    SBN_ModuleBindingEntry_t *BindingEnt = UT_SBN_MODULE_BINDINGS;
    SBN_ModuleIdx_t           i;
    static char               ModNameBuf[SBN_MISSION_MAX_MOD_CNT][CFE_MISSION_MAX_API_LEN];
    static char               SymNameBuf[SBN_MISSION_MAX_MOD_CNT][CFE_MISSION_MAX_API_LEN];

    i = SBN_MISSION_MAX_MOD_CNT;
    while (i > 0)
    {
        --i;
        if (BindingEnt->ModName == NULL)
        {
            strncpy(ModNameBuf[i], Name, sizeof(ModNameBuf[i]));
            BindingEnt->ModName = ModNameBuf[i];

            snprintf(SymNameBuf[i], sizeof(SymNameBuf[i]), "SBN_%s_Ops", Name);
            BindingEnt->SymName = SymNameBuf[i];

            BindingEnt->Intf = IfOps;

            break;
        }
        ++BindingEnt;
    }
}

SBN_Status_t ProtoInitModule_Nominal(int ProtoVersion, SBN_EventID_t BaseEID, SBN_ProtocolOutlet_t *Outlet)
{
    return SBN_SUCCESS;
} /* end ProtoInitModule_Nominal() */

SBN_Status_t InitNet_Nominal(SBN_NetInterface_t *Net)
{
    Net->Configured = true;
    return SBN_SUCCESS;
} /* end InitNet_Nominal() */

SBN_Status_t LoadNet_Nominal(SBN_NetInterface_t *Net, const char *Address)
{
    return SBN_SUCCESS;
} /* end InitNet_Nominal() */

SBN_Status_t InitPeer_Nominal(SBN_PeerInterface_t *Peer)
{
    return SBN_SUCCESS;
} /* end InitPeer_Nominal() */

SBN_Status_t RecvFromNet_Nominal(SBN_NetInterface_t *Net,
                                 SBN_MsgType_t      *MsgTypePtr,
                                 SBN_MsgSz_t        *MsgSzPtr,
                                 SBN_ProcessorID_t  *ProcessorIDPtr,
                                 SBN_SpacecraftID_t *SpacecraftIDPtr,
                                 SBN_BufferDesc_t   *BufD)
{
    *ProcessorIDPtr = 1235;

    return SBN_SUCCESS;
} /* end RecvFromNet_Nominal() */

SBN_Status_t LoadPeer_Nominal(SBN_PeerInterface_t *Peer, const char *Address)
{
    return SBN_SUCCESS;
} /* end LoadPeer_Nominal() */

SBN_Status_t UnloadNet_Nominal(SBN_NetInterface_t *Net)
{
    return SBN_SUCCESS;
} /* end UnloadNet_Nominal() */

SBN_Status_t UnloadPeer_Nominal(SBN_PeerInterface_t *Net)
{
    return SBN_SUCCESS;
} /* end UnloadPeer_Nominal() */

SBN_Status_t PollPeer_Nominal(SBN_PeerInterface_t *Peer)
{
    return SBN_SUCCESS;
} /* end PollPeer_Nominal() */

SBN_Status_t Send_Nominal(SBN_PeerInterface_t *Peer, SBN_MsgType_t MsgType, SBN_MsgSz_t MsgSz, SBN_BufferDesc_t *BufD)
{
    return SBN_SUCCESS;
} /* end Send_Nominal() */

SBN_Status_t Send_Err(SBN_PeerInterface_t *Peer, SBN_MsgType_t MsgType, SBN_MsgSz_t MsgSz, SBN_BufferDesc_t *BufD)
{
    return SBN_ERROR;
} /* end Send_Err() */

SBN_IfOps_t IfOps = { .InitModule   = ProtoInitModule_Nominal,
                      .InitNet      = InitNet_Nominal,
                      .InitPeer     = InitPeer_Nominal,
                      .LoadNet      = LoadNet_Nominal,
                      .LoadPeer     = LoadPeer_Nominal,
                      .PollPeer     = PollPeer_Nominal,
                      .Send         = Send_Nominal,
                      .RecvFromPeer = NULL,
                      .RecvFromNet  = RecvFromNet_Nominal,
                      .UnloadNet    = UnloadNet_Nominal,
                      .UnloadPeer   = UnloadPeer_Nominal }; /* end IfOps */

SBN_IfOps_t *IfOpsPtr = &IfOps;

SBN_Status_t FilterInitModule_Nominal(int FilterVersion, SBN_EventID_t BaseEID)
{
    return SBN_SUCCESS;
} /* end InitFilterModule() */

SBN_FilterInterface_t FilterInterface = { .InitModule = FilterInitModule_Nominal,
                                          .FilterRecv = NULL,
                                          .FilterSend = NULL,
                                          .RemapMID   = NULL }; /* end FilterInterface */

SBN_FilterInterface_t *FilterInterfacePtr = &FilterInterface;

/********************************** table ************************************/

SBN_ConfTbl_t NominalTbl = {.ProtocolModules = {{.Name        = "UDP",
                                                 .LibFileName = "/cf/sbn_udp.so",
                                                 .LibSymbol   = "SBN_UDP_Ops",
                                                 .BaseEID     = 0x0100}},
                            .ProtocolCnt     = 1,
                            .FilterModules   = {{.Name        = "CCSDS Endian",
                                                 .LibFileName = "/cf/sbn_f_ccsds_end.so",
                                                 .LibSymbol   = "SBN_F_CCSDS_End",
                                                 .BaseEID     = 0x1000}},
                            .FilterCnt       = 1,

                            .Peers =
                                {
                                    {/* [0] */
                                     .ProcessorID  = 1234,
                                     .SpacecraftID = 5678,
                                     .NetNum       = 0,
                                     .ProtocolName = "UDP",
                                     .Filters      = {"CCSDS Endian"},
                                     .Address      = "127.0.0.1:2234",
                                     .TaskFlags    = SBN_TASK_POLL},
                                    {/* [1] */
                                     .ProcessorID  = 1235,
                                     .SpacecraftID = 5678,
                                     .NetNum       = 0,
                                     .ProtocolName = "UDP",
                                     .Filters      = {"CCSDS Endian"},
                                     .Address      = "127.0.0.1:2235",
                                     .TaskFlags    = SBN_TASK_POLL},
                                },
                            .PeerCnt = 2}; /* end NominalTbl */

SBN_ConfTbl_t *NominalTblPtr = &NominalTbl;

/********************************** globals ************************************/
SBN_ProcessorID_t    ProcessorID  = SBN_UT_LOCAL_PROCESSOR_ID;
SBN_SpacecraftID_t   SpacecraftID = SBN_UT_SPACECRAFT_ID;
SBN_NetInterface_t  *NetPtr       = NULL;
SBN_PeerInterface_t *PeerPtr      = NULL;
SBN_NetRecord_t     *NetRec       = NULL;
SBN_PeerRecord_t    *PeerRec      = NULL;

/* SBN tries to look up the symbol of the protocol or filter module using OS_SymbolLookup, if it
 * finds it (because ES loaded it) it does nothing; if it does not, it tries to load the symbol.
 * This hook forces the OS_SymbolLookup to fail the first time but succeed the second time and
 * load the symbol into the data buffer so that the "load" has been performed successfully.
 */
int32 SymLookHook(void *UserObj, int32 StubRetcode, uint32 CallCount, const UT_StubContext_t *Context)
{
    static char LastSeen[32] = { 0 };
    char       *SymbolName   = (char *)Context->ArgPtr[1];

    /* this forces the SBN_LoadConf_Module() function to call ModuleLoad */

    /* we've seen this symbol already, time to load */
    if (!strcmp(SymbolName, LastSeen))
    {
        if (!strcmp(SymbolName, "SBN_UDP_Ops"))
        {
            /* the stub will read this into the addr */
            UT_SetDataBuffer(UT_KEY(OS_SymbolLookup), &IfOpsPtr, sizeof(IfOpsPtr), false);
        }
        else if (!strcmp(SymbolName, "SBN_F_CCSDS_End"))
        {
            /* the stub will read this into the addr */
            UT_SetDataBuffer(UT_KEY(OS_SymbolLookup), &FilterInterfacePtr, sizeof(FilterInterfacePtr), false);
        } /* end if */

        return OS_SUCCESS;
    }
    else
    {
        strcpy(LastSeen, SymbolName); /* so that next call succeeds */

        return 1;
    } /* end if */
} /* end SymLookHook() */

/* A handler that bumps the worker count with every call */
void UT_CondVarWait_Worker_Handler(void *UserObj, UT_EntryKey_t FuncKey, const UT_StubContext_t *Context)
{
    if (SBN_WorkQueue.ShouldExit)
    {
        if (SBN_WorkQueue.NumWorkers > 0)
        {
            --SBN_WorkQueue.NumWorkers;
        }
    }
    else if (SBN_WorkQueue.NumWorkers < SBN_PLATFORM_NUM_WORKER_TASKS)
    {
        ++SBN_WorkQueue.NumWorkers;
    }
}

void SBN_UT_Handler_Module_GetProtocolIf(void *UserObj, UT_EntryKey_t FuncKey, const UT_StubContext_t *Context)
{
    const SBN_IfOps_t **ProtoIf = UT_Hook_GetArgValueByName(Context, "ProtoIf", const SBN_IfOps_t **);

    if (ProtoIf != NULL)
    {
        *ProtoIf = UserObj;
    }
}
void SBN_UT_Handler_Module_GetFilterIf(void *UserObj, UT_EntryKey_t FuncKey, const UT_StubContext_t *Context)
{
    const SBN_FilterInterface_t **FilterIf =
        UT_Hook_GetArgValueByName(Context, "FilterIf", const SBN_FilterInterface_t **);

    if (FilterIf != NULL)
    {
        *FilterIf = UserObj;
    }
}

void START_fn(const char *func, int line)
{
    UT_ResetState(0);
    printf("Start item %s (%d)\n", func, line);
    memset(&SBN_AppData, 0, sizeof(SBN_AppData));

    NetRec        = &SBN_AppData.NetRecords[0];
    NetRec->NetId = SBN_NETID_C(CFE_ResourceId_FromInteger(SBN_PLATFORM_MAX_NETS));

    PeerRec         = &SBN_AppData.PeerRecords[0];
    PeerRec->PeerId = SBN_PEERID_C(CFE_ResourceId_FromInteger(2 * SBN_MISSION_MAX_PEER_CNT));
    PeerRec->NetId  = NetRec->NetId;

    NetPtr  = SBN_Net_GetIntfData(NetRec);
    PeerPtr = SBN_Peer_GetIntfData(PeerRec);

    SBN_AppData.NetCnt    = 1;
    SBN_AppData.NetIds[0] = NetRec->NetId;
    NetPtr->PeerCnt       = 1;
    NetPtr->Configured    = 1;
    NetPtr->PeerIds[0]    = PeerRec->PeerId;

    PeerPtr->ProcessorID  = SBN_UT_PEER_PROCESSOR_ID;
    PeerPtr->SpacecraftID = SBN_UT_SPACECRAFT_ID;
    PeerPtr->Net          = NetPtr;
    NetPtr->IfOps         = &IfOps;

    UT_SetHookFunction(UT_KEY(OS_SymbolLookup), SymLookHook, NULL);
    UT_SetHandlerFunction(UT_KEY(OS_CondVarWait), UT_CondVarWait_Worker_Handler, NULL);

    UT_SetDefaultReturnValue(UT_KEY(CFE_PSP_GetProcessorId), ProcessorID);
    UT_SetDefaultReturnValue(UT_KEY(CFE_PSP_GetSpacecraftId), SpacecraftID);

    UT_SetHandlerFunction(UT_KEY(SBN_Module_GetProtocolIf), SBN_UT_Handler_Module_GetProtocolIf, &IfOps);
    UT_SetHandlerFunction(UT_KEY(SBN_Module_GetFilterIf), SBN_UT_Handler_Module_GetFilterIf, &FilterInterface);

    UT_SetDefaultReturnValue(UT_KEY(SBN_LocatePeerRecordInNet), (UT_IntReturn_t)PeerRec);
    UT_SetDefaultReturnValue(UT_KEY(SBN_LocateNetRecordByExtIdx), (UT_IntReturn_t)NetRec);

    memset(UT_SBN_MODULE_BINDINGS, 0, sizeof(UT_SBN_MODULE_BINDINGS));

} /* end START_fn() */
