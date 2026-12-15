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
#include <string.h>

#include "sbn_error.h"
#include "sbn_app.h"
#include "sbn_outbound.h"
#include "sbn_filter.h"
#include "sbn_worker.h"
#include "sbn_connection.h"
#include "sbn_encode.h"

/*----------------------------------------------------------------
 *
 * Local Helper function, not used outside of this unit
 * Marks the peer as ready for outbound data servicing
 *
 *-----------------------------------------------------------------*/
static void SBN_Outbound_AddDataSchedule(SBN_PeerRecord_t *PeerRec)
{
    SBN_Worker_WorkItem_t WorkItem;

    memset(&WorkItem, 0, sizeof(WorkItem));

    WorkItem.JobType           = SBN_Worker_JobType_PEER_OUTBOUND;
    WorkItem.Info.Comms.PeerId = SBN_PeerRecordGetID(PeerRec);
    WorkItem.Info.Comms.NetId  = PeerRec->NetId;

    SBN_Worker_ScheduleJob(&PeerRec->Sched.LastOutboundJobId, &WorkItem);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
bool SBN_Outbound_IsScheduled(SBN_PeerRecord_t *PeerRec)
{
    return (SBN_Worker_IsJobPending(PeerRec->Sched.LastOutboundJobId));
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
SBN_Status_t SBN_Outbound_SendToPeer(SBN_BufferDesc_t *BufD, SBN_PeerInterface_t *Peer, SBN_MsgType_t MsgType)
{
    SBN_NetInterface_t *Net;
    SBN_Status_t        SBN_Status;
    size_t              MsgSz;

    Net = Peer->Net;

    /* There should have been space reserved for the header */
    MsgSz = SBN_NetBuffer_GetPosition(&BufD->NetBuf);
    if (MsgSz > SBN_PACKED_HDR_SZ)
    {
        MsgSz -= SBN_PACKED_HDR_SZ;
    }
    else
    {
        MsgSz = 0;
    }

    SBN_Status = Net->IfOps->Send(Peer, MsgType, MsgSz, BufD);

    if (SBN_Status != SBN_SUCCESS)
    {
        Peer->Counts.SendErrCnt++;
    }
    else
    {
        Peer->Counts.SendCnt++;
    }

    /* for clients that need a poll or heartbeat, update time even when failing */
    OS_GetLocalTime(&Peer->LastSend);

    return SBN_Status;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
SBN_Status_t SBN_Outbound_ForwardMsg(SBN_BufferDesc_t *BufD, const CFE_SB_Buffer_t *BufPtr, SBN_PeerInterface_t *Peer)
{
    SBN_Status_t SBN_Status;
    size_t       PackSz;

    /* Apply the mutation filter.  This is done on a copy of the HEADER only.
     * The intent here is to minimize the amount which is thrown out if this
     * decides not to forward the message.  Historically the payload of SB app
     * messages is a black box to SBN, so the filter could not have actually
     * modified the payload in any sort of known manner. */
    memcpy(&BufD->ProtoMsg.AppMsg, &BufPtr->Msg, sizeof(CFE_MSG_Message_t));
    SBN_Status = SBN_Filter_Mutation(BufD, Peer, SBN_Filter_Direction_OUTBOUND);

    if (SBN_Status == SBN_SUCCESS)
    {
        /* This packs the result of the Mutation filter, which might be different than the original */
        PackSz = SBN_Codec_PackSbMsgHeader(SBN_NetBuffer_GetTail(&BufD->NetBuf),
                                           SBN_NetBuffer_GetAvail(&BufD->NetBuf),
                                           &BufD->ProtoMsg.AppMsg);
        if (PackSz != 0)
        {
            SBN_NetBuffer_Advance(&BufD->NetBuf, PackSz);
            PackSz = SBN_Codec_PackSbMsgPayload(SBN_NetBuffer_GetTail(&BufD->NetBuf),
                                                SBN_NetBuffer_GetAvail(&BufD->NetBuf),
                                                &BufD->ProtoMsg.AppMsg,
                                                BufPtr);
        }

        if (PackSz == 0)
        {
            /* This is an error */
            SBN_Status = SBN_ERROR;
        }
        else
        {
            SBN_NetBuffer_Advance(&BufD->NetBuf, PackSz);

            SBN_Status = SBN_Outbound_SendToPeer(BufD, Peer, SBN_APP_MSG);
        }
    }

    return SBN_Status;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
SBN_Status_t SBN_Outbound_ProcessAppPipe(SBN_PeerRecord_t *PeerRec, SBN_BufferDesc_t *BufD)
{
    const CFE_SB_Buffer_t *BufPtr;
    CFE_Status_t           CFE_Status;
    SBN_Status_t           SBN_Status;
    int32                  TimeOut;

    SBN_PeerInterface_t *Peer = SBN_Peer_GetIntfData(PeerRec);

    if (PeerRec->Sched.OutboundAutoReschedule)
    {
        /* Emulate a dedicated task by pending on the pipe, but not forever */
        /* Notably this needs to pause looking for data to check subscriptions */
        TimeOut = SBN_PLATFORM_WORKER_WAIT_TIME_MSEC;
    }
    else
    {
        /* A normal Poll */
        TimeOut = CFE_SB_POLL;
    }

    CFE_Status = CFE_SB_ReceiveBuffer((CFE_SB_Buffer_t **)&BufPtr, Peer->Pipe, TimeOut);
    if (CFE_Status == CFE_SUCCESS)
    {
        /* We can apply a gatekeeper filter immediately, as it is read-only */
        SBN_Status = SBN_Filter_Gatekeeper(&BufPtr->Msg, Peer, SBN_Filter_Direction_OUTBOUND);
        if (SBN_Status == SBN_SUCCESS)
        {
            SBN_Status = SBN_Outbound_ForwardMsg(BufD, BufPtr, Peer);
        }
        else if (SBN_Status == SBN_IF_EMPTY)
        {
            /* The filter indicated the message should be dropped.  Do nothing. */
            SBN_Status = SBN_SUCCESS;
        }
    }
    else if (CFE_Status == CFE_SB_TIME_OUT || CFE_Status == CFE_SB_NO_MESSAGE)
    {
        /* These two status codes are acceptable, anything else is a problem */
        SBN_Status = SBN_FINISHED;
    }
    else
    {
        SBN_Status = SBN_ERROR;
    }

    return SBN_Status;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
void SBN_Outbound_ServicePeer(SBN_PeerRecord_t *PeerRec, SBN_BufferDesc_t *BufD, int32 MsgLim)
{
    SBN_Status_t        SBN_Status;
    bool                IsOK;
    SBN_NetBufferDesc_t OrigNetBuffer;

    enum
    {
        SBN_OUTBOUND_START            = 0,
        SBN_OUTBOUND_CHECK_CONNECTION = 1,
        SBN_OUTBOUND_SYNC_SUBS        = 2,
        SBN_OUTBOUND_CHECK_PIPE       = 3,
        SBN_OUTBOUND_READ_PIPE        = 4,
        SBN_OUTBOUND_DONE             = 5
    } ServiceState;

    IsOK         = true;
    ServiceState = SBN_OUTBOUND_START;

    /* Reserve space at the beginning of the buffer for the (future) SBN header */
    if (SBN_NetBuffer_GetAvail(&BufD->NetBuf) < SBN_PACKED_HDR_SZ)
    {
        /* This should not happen */
        return;
    }

    SBN_NetBuffer_Advance(&BufD->NetBuf, SBN_PACKED_HDR_SZ);

    /* Save this so it can be restored later */
    OrigNetBuffer = BufD->NetBuf;

    /* Now move on to data passing */
    while (ServiceState != SBN_OUTBOUND_DONE && MsgLim > 0)
    {
        BufD->NetBuf = OrigNetBuffer; /* always reset the buffer on each pass */
        SBN_Status   = SBN_FINISHED;

        switch (ServiceState)
        {
            case SBN_OUTBOUND_CHECK_CONNECTION:
                /* This may send heartbeats or announcements to the peer */
                /* This is done independently of whether the connection is ready for data */
                SBN_Connection_CheckPeer(PeerRec, BufD);
                IsOK = (PeerRec->Intf.Connected && PeerRec->Priv.ProtoMsgSent);
                break;

            case SBN_OUTBOUND_SYNC_SUBS:
                SBN_Status = SBN_Subs_UpdateConnectedPeerRemoteSubs(PeerRec, BufD);
                IsOK       = (SBN_Status == SBN_SUCCESS || SBN_Status == SBN_FINISHED);
                break;

            case SBN_OUTBOUND_CHECK_PIPE:
                /* Confirm that the local pipe is OK before trying to read it.
                 * This is not really an error if false, just means the management
                 * task has work to do.  Notably this will prevent re-scheduling
                 * until the main task runs and does its thing. */
                IsOK = CFE_RESOURCEID_TEST_DEFINED(PeerRec->Intf.Pipe);
                break;

            case SBN_OUTBOUND_READ_PIPE:
                SBN_Status = SBN_Outbound_ProcessAppPipe(PeerRec, BufD);
                IsOK       = (SBN_Status == SBN_SUCCESS || SBN_Status == SBN_FINISHED);
                break;

            default:
                /* This exists just to satisfy the default case requirement */
                break;
        }

        if (!IsOK)
        {
            break;
        }

        if (SBN_Status == SBN_FINISHED)
        {
            ++ServiceState;
        }
        else
        {
            --MsgLim;
        }
    }

    if (PeerRec->Sched.OutboundAutoReschedule && IsOK)
    {
        /* In task mode, immediately reschedule this same job */
        SBN_Outbound_AddDataSchedule(PeerRec);
    }
}

/*----------------------------------------------------------------
 *
 * Local Helper function, not used outside of this unit
 * Checks for peers that have disconnected and updates state accordingly
 *
 *-----------------------------------------------------------------*/
static SBN_Status_t SBN_Outbound_DoPollCycle(SBN_PeerRecord_t *PeerRec, void *Arg)
{
    /* Upon initial connection or disconnection, we need to do some internal housekeeping
     * on the SB pipe and its configuration/subscriptions.  When initially connected, the
     * pipe does not exist and needs to be created.  When initially disconnected, the pipe
     * still exists and needs to be removed.  We should not pass outbound data until these
     * two are in agreement, meaning our pipe config has caught up with the connection */

    bool IsPipeValid = CFE_RESOURCEID_TEST_DEFINED(PeerRec->Intf.Pipe);

    /* The actual work is done by helper threads, just schedule it. */
    if (PeerRec->Intf.Connected == IsPipeValid && !SBN_Outbound_IsScheduled(PeerRec))
    {
        SBN_Outbound_AddDataSchedule(PeerRec);
    }

    return SBN_SUCCESS;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in header file for argument/return detail
 *
 *-----------------------------------------------------------------*/
void SBN_Outbound_PollCycle(void)
{
    SBN_ForEachConfiguredPeer(SBN_Outbound_DoPollCycle, NULL);
}
