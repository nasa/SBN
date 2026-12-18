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

/*
 ** Include Files
 */
#include "sbn_error.h"
#include "sbn_app.h"
#include "sbn_worker.h"
#include "sbn_resource.h"
#include "sbn_connection.h"
#include "sbn_filter.h"
#include "sbn_encode.h"

/*----------------------------------------------------------------
 *
 * Local Helper function, not used outside of this unit
 * Marks the peer as ready for inbound data servicing
 *
 *-----------------------------------------------------------------*/
static void SBN_Inbound_AddPeerDataSchedule(SBN_PeerRecord_t *PeerRec)
{
    SBN_Worker_WorkItem_t WorkItem;

    memset(&WorkItem, 0, sizeof(WorkItem));

    WorkItem.Info.Comms.NetId  = PeerRec->NetId;
    WorkItem.Info.Comms.PeerId = SBN_PeerRecordGetID(PeerRec);
    WorkItem.JobType           = SBN_Worker_JobType_PEER_INBOUND;

    SBN_Worker_ScheduleJob(&PeerRec->Sched.LastInboundJobId, &WorkItem);
}

/*----------------------------------------------------------------
 *
 * Local Helper function, not used outside of this unit
 * Marks the net as ready for outbound data servicing
 *
 *-----------------------------------------------------------------*/
static void SBN_Inbound_AddNetDataSchedule(SBN_NetRecord_t *NetRec)
{
    SBN_Worker_WorkItem_t WorkItem;

    memset(&WorkItem, 0, sizeof(WorkItem));

    WorkItem.Info.Comms.NetId = SBN_NetRecordGetID(NetRec);
    WorkItem.JobType          = SBN_Worker_JobType_NET_INBOUND;

    SBN_Worker_ScheduleJob(&NetRec->Sched.LastInboundJobId, &WorkItem);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
bool SBN_Inbound_IsPeerScheduled(SBN_PeerRecord_t *PeerRec)
{
    return (SBN_Worker_IsJobPending(PeerRec->Sched.LastInboundJobId));
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
bool SBN_Inbound_IsNetScheduled(SBN_NetRecord_t *NetRec)
{
    return (SBN_Worker_IsJobPending(NetRec->Sched.LastInboundJobId));
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
SBN_Status_t SBN_Inbound_ForwardMsg(SBN_BufferDesc_t *BufD, SBN_PeerRecord_t *PeerRec)
{
    SBN_Status_t         SBN_Status;
    CFE_Status_t         CFE_Status;
    SBN_PeerInterface_t *Peer;
    size_t               UnpackSz;
    CFE_SB_Buffer_t     *SbBuf;

    Peer  = SBN_Peer_GetIntfData(PeerRec);
    SbBuf = NULL;

    /* First unpack only the header, to see if we should pass this through */
    UnpackSz = SBN_Codec_UnpackSbMsgHeader(&BufD->ProtoMsg.AppMsg,
                                           SBN_NetBuffer_GetAvail(&BufD->NetBuf),
                                           SBN_NetBuffer_GetTail(&BufD->NetBuf));
    if (UnpackSz == 0)
    {
        SBN_Status = SBN_ERROR;
    }
    else
    {
        /* track that the header was decoded */
        SBN_NetBuffer_Advance(&BufD->NetBuf, UnpackSz);

        /* Now apply any mutations (this may change/update the MsgId) */
        SBN_Status = SBN_Filter_Gatekeeper(&BufD->ProtoMsg.AppMsg, Peer, SBN_Filter_Direction_INBOUND);
    }

    /* includes SBN_IF_EMPTY, for when filter recommends removing */
    if (SBN_Status == SBN_SUCCESS)
    {
        UnpackSz = SBN_Codec_UnpackSbMsgPayload(&SbBuf,
                                                &BufD->ProtoMsg.AppMsg,
                                                SBN_NetBuffer_GetAvail(&BufD->NetBuf),
                                                SBN_NetBuffer_GetTail(&BufD->NetBuf));

        if (SbBuf == NULL || UnpackSz == 0)
        {
            EVSSendErr(SBN_SB_EID, "SBN_Codec_UnpackSbMsgPayload error (Size=0x%x)", (unsigned int)UnpackSz);

            SBN_Status = SBN_ERROR;
        }
        else
        {
            /* this is just to track that it was decoded */
            SBN_NetBuffer_Advance(&BufD->NetBuf, UnpackSz);

            CFE_Status = CFE_SB_TransmitBuffer(SbBuf, false);

            if (CFE_Status == CFE_SUCCESS)
            {
                /* The SB consumes/recycles the buffer after a successful transmit */
                SbBuf = NULL;
            }
            else
            {
                EVSSendErr(SBN_SB_EID, "CFE_SB_TransmitBuffer error (Status=%d)", (int)CFE_Status);
                SBN_Status = SBN_ERROR;
            }
        }
    }

    if (SBN_Status != SBN_SUCCESS && SbBuf != NULL)
    {
        /* Be sure to de-allocate the buffer if an error happened */
        CFE_SB_ReleaseMessageBuffer(SbBuf);
    }

    return SBN_Status;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
SBN_Status_t SBN_Inbound_ProcessMsg(SBN_BufferDesc_t *BufD, SBN_PeerRecord_t *PeerRec, SBN_MsgType_t MsgType)
{
    static const char    FAIL_PREFIX[] = "ERROR: could not process peer message:";
    SBN_PeerInterface_t *Peer;
    SBN_Status_t         SBN_Status;

    Peer = SBN_Peer_GetIntfData(PeerRec);

    /* Everything that comes through here (including protocol messages) bumps the recv time */
    OS_GetLocalTime(&Peer->LastRecv);
    Peer->Counts.RecvCnt++;

    /* Check if message is protocol-specific (unkown to SBN core) */
    if (MsgType & SBN_MODULE_SPECIFIC_MESSAGE_ID_MASK)
    {
        EVSSendDbg(SBN_PEERTASK_EID, "SBN received module-specific message type: 0x%08x", (unsigned int)MsgType);
        SBN_Status = SBN_FINISHED; /* benign flag to not try processing the message any more */
    }
    else if (MsgType == SBN_APP_MSG)
    {
        /* [Un-]Apply any mutations (this may change/update the MsgId) */
        /* This might change the size of the message. It will also prune the buffer to the actual size. */
        SBN_Status = SBN_Filter_Mutation(BufD, Peer, SBN_Filter_Direction_INBOUND);
    }
    else
    {
        SBN_Status = SBN_SUCCESS;
    }

    if (SBN_Status != SBN_SUCCESS)
    {
        return SBN_Status;
    }

    /*
     * For remainder of processing, prune the buffer to the actual size
     * Up to this point, the tail position refers to the amount of data recvd from the network (frame size)
     * and the MaxSz was the size of the holding buffer.
     * Going forward, the raw frame size will be in MaxSz, and the tail position should track what
     * has been _decoded_ so far, which right now is always just the SBN header.
     */
    BufD->NetBuf.MaxSz   = BufD->NetBuf.TailPos;
    BufD->NetBuf.TailPos = SBN_PACKED_HDR_SZ;

    switch (MsgType)
    {
        case SBN_NO_MSG:
            SBN_Status = SBN_SUCCESS;
            break;
        case SBN_PROTO_MSG:
            SBN_Status = SBN_Connection_RecvProtocolVersionMsg(BufD, PeerRec);
            break;
        case SBN_APP_MSG:
            SBN_Status = SBN_Inbound_ForwardMsg(BufD, PeerRec);
            break;
        case SBN_SUB_MSG:
            SBN_Status = SBN_Subs_ProcessMsgFromPeer(PeerRec, BufD, true);
            break;
        case SBN_UNSUB_MSG:
            SBN_Status = SBN_Subs_ProcessMsgFromPeer(PeerRec, BufD, false);
            break;
        default:
            /* Should I generate an event? Probably... */
            EVSSendErr(SBN_PEERTASK_EID, "%s unknown message type 0x%08x", FAIL_PREFIX, (unsigned int)MsgType);
            SBN_Status = SBN_ERROR;
            break;
    } /* end switch */

    return SBN_Status;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
void SBN_Inbound_ServicePeer(SBN_PeerRecord_t *PeerRec, SBN_BufferDesc_t *BufD, int32 MsgLim)
{
    SBN_Status_t         Status;
    SBN_MsgSz_t          LocalMsgSz;
    SBN_MsgType_t        LocalMsgType;
    SBN_NetBufferDesc_t  OrigNetBuffer;
    SBN_PeerInterface_t *Peer;
    SBN_NetInterface_t  *Net;
    bool                 IsOK;

    Peer = SBN_Peer_GetIntfData(PeerRec);
    Net  = Peer->Net;
    IsOK = Peer->Connected;

    /* Snapshot the original net buffer, this allows it to be reset each loop */
    OrigNetBuffer = BufD->NetBuf;

    EVSSendDbg(SBN_PEERTASK_EID, "Try to receive from peer...");

    while (MsgLim > 0 && IsOK)
    {
        --MsgLim;

        /* Reset the net buf */
        BufD->NetBuf = OrigNetBuffer;

        Status = Net->IfOps->RecvFromPeer(Peer, &LocalMsgType, &LocalMsgSz, BufD);

        if (Status == SBN_IF_EMPTY)
        {
            /* fine */
            break;
        }
        if (Status == SBN_SUCCESS)
        {
            SBN_Inbound_ProcessMsg(BufD, PeerRec, LocalMsgType);
        }
        else
        {
            /* This is a problem */
            Peer->Counts.RecvErrCnt++;
            IsOK = false;

            /* send an event as this is not expected */
            EVSSendErr(SBN_PEERTASK_EID,
                       "%s failed for peer %d: status=%d",
                       __func__,
                       SBN_PeerId_AsInt(SBN_PeerRecordGetID(PeerRec)),
                       (int)Status);
        }
    }

    if (PeerRec->Sched.InboundAutoReschedule && IsOK)
    {
        /* In task mode, immediately reschedule this same job */
        SBN_Inbound_AddPeerDataSchedule(PeerRec);
    }
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
void SBN_Inbound_ServiceNet(SBN_NetRecord_t *NetRec, SBN_BufferDesc_t *BufD, int32 MsgLim)
{
    SBN_Status_t        Status;
    SBN_MsgSz_t         LocalMsgSz;
    SBN_MsgType_t       LocalMsgType;
    SBN_ProcessorID_t   LocalProcessorID;
    SBN_SpacecraftID_t  LocalSpacecraftID;
    SBN_PeerRecord_t   *PeerRec;
    SBN_NetInterface_t *Net;
    SBN_NetBufferDesc_t OrigNetBuffer;
    bool                IsOK;

    Net  = SBN_Net_GetIntfData(NetRec);
    IsOK = true;

    /* Snapshot the original net buffer, this allows it to be reset each loop */
    OrigNetBuffer = BufD->NetBuf;

    EVSSendDbg(SBN_PEERTASK_EID, "Try to receive from net...");

    while (MsgLim > 0 && IsOK)
    {
        --MsgLim;

        /* Reset the net buf */
        BufD->NetBuf = OrigNetBuffer;

        Status = Net->IfOps->RecvFromNet(Net, &LocalMsgType, &LocalMsgSz, &LocalProcessorID, &LocalSpacecraftID, BufD);

        if (Status == SBN_IF_EMPTY)
        {
            /* fine */
            break;
        }
        if (Status == SBN_SUCCESS)
        {
            PeerRec = SBN_GetPeerRecord(NetRec, LocalProcessorID, LocalSpacecraftID);
            if (!PeerRec)
            {
                EVSSendErr(SBN_PEERTASK_EID, "%s: unknown peer (ProcessorID=%d)", __func__, (int)LocalProcessorID);
            }
            else
            {
                SBN_Inbound_ProcessMsg(BufD, PeerRec, LocalMsgType);
            }
        }
        else
        {
            /* Note - there is not a counter at the net level */
            IsOK = false;

            /* this should generally not happen on properly configured nets */
            EVSSendErr(SBN_PEERTASK_EID,
                       "%s failed for net %d: status=%d",
                       __func__,
                       SBN_NetId_AsInt(SBN_NetRecordGetID(NetRec)),
                       (int)Status);
        }
    }

    if (NetRec->Sched.InboundAutoReschedule && IsOK)
    {
        /* In task mode, immediately reschedule this same job */
        SBN_Inbound_AddNetDataSchedule(NetRec);
    }
}

/*----------------------------------------------------------------
 *
 * Local Helper function, not used outside of this unit
 * Checks if the net is ready for inbound data servicing
 *
 *-----------------------------------------------------------------*/
static SBN_Status_t SBN_DoInboundNetPollCycle(SBN_NetRecord_t *NetRec, void *Arg)
{
    if (NetRec->Sched.InboundSchedulingEnabled && !SBN_Inbound_IsNetScheduled(NetRec))
    {
        SBN_Inbound_AddNetDataSchedule(NetRec);
    }

    return SBN_SUCCESS;
}

/*----------------------------------------------------------------
 *
 * Local Helper function, not used outside of this unit
 * Checks if the peer is ready for inbound data servicing
 *
 *-----------------------------------------------------------------*/
static SBN_Status_t SBN_DoInboundPeerPollCycle(SBN_PeerRecord_t *PeerRec, void *Arg)
{
    if (PeerRec->Sched.InboundSchedulingEnabled && !SBN_Inbound_IsPeerScheduled(PeerRec))
    {
        SBN_Inbound_AddPeerDataSchedule(PeerRec);
    }

    return SBN_SUCCESS;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
void SBN_Inbound_PollCycle(void)
{
    SBN_ForEachConfiguredNet(SBN_DoInboundNetPollCycle, NULL);
    SBN_ForEachConfiguredPeer(SBN_DoInboundPeerPollCycle, NULL);
}
