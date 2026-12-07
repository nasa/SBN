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
#include "sbn_worker.h"
#include "sbn_error.h"

static void SBN_UT_Worker_ScheduleJobHandler(void *UserObj, UT_EntryKey_t FuncKey, const UT_StubContext_t *Context)
{
    SBN_Worker_WorkItem_t *Scheduled = UserObj;
    uint32                 JobIdScheduled;

    if (Scheduled != NULL)
    {
        SBN_Worker_ScheduleJob(&JobIdScheduled, Scheduled);
    }

    /* This is needed to get out of what would be an endless loop otherwise */
    if (UT_GetStubCount(FuncKey) >= 10)
    {
        SBN_WorkQueue.ShouldExit = true;
    }
}

static void SBN_UT_Worker_IncrementCountHandler(void *UserObj, UT_EntryKey_t FuncKey, const UT_StubContext_t *Context)
{
    uint32 *Count = UserObj;

    ++(*Count);
    if (UT_GetStubCount(FuncKey) >= 10)
    {
        SBN_WorkQueue.ShouldExit = true;
    }
}

void Test_SBN_Worker_GetAssignment(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_GetAssignment(SBN_Worker_WorkItem_t *Assignment);
     */
    SBN_Worker_WorkItem_t Scheduled;
    SBN_Worker_WorkItem_t Assignment;
    uint32                JobId1;
    uint32                JobId2;
    uint32                JobIdScheduled;

    memset(&Assignment, 0xFF, sizeof(Assignment));
    memset(&Scheduled, 0xFF, sizeof(Scheduled));
    Scheduled.JobType = SBN_Worker_JobType_PEER_INBOUND;

    /* Jobs issued while "ShouldRun" is false get dropped */
    SBN_WorkQueue.ShouldRun  = false;
    SBN_WorkQueue.ShouldExit = true;
    UtAssert_BOOL_FALSE(SBN_Worker_ScheduleJob(&JobIdScheduled, &Scheduled));
    UtAssert_VOIDCALL(SBN_Worker_GetAssignment(&JobId1, &Assignment));
    UtAssert_STUB_COUNT(OS_CondVarBroadcast, 1);
    UtAssert_UINT32_EQ(Assignment.JobType, SBN_Worker_JobType_NONE);

    SBN_WorkQueue.ShouldExit = false;
    SBN_WorkQueue.ShouldRun  = true;
    UtAssert_BOOL_TRUE(SBN_Worker_ScheduleJob(&JobIdScheduled, &Scheduled));
    UtAssert_BOOL_TRUE(SBN_Worker_ScheduleJob(&JobIdScheduled, &Scheduled));
    UtAssert_VOIDCALL(SBN_Worker_GetAssignment(&JobId1, &Assignment));
    UtAssert_VOIDCALL(SBN_Worker_GetAssignment(&JobId2, &Assignment));
    UtAssert_UINT32_EQ(JobId1, JobIdScheduled - 1);
    UtAssert_UINT32_EQ(JobId2, JobIdScheduled);

    /* Both jobs should be reported as pending */
    UtAssert_BOOL_TRUE(SBN_Worker_IsJobPending(JobId1));
    UtAssert_BOOL_TRUE(SBN_Worker_IsJobPending(JobId2));

    /* After completing Job 2, Job 1 is still pending */
    UtAssert_VOIDCALL(SBN_Worker_MarkJobComplete(JobId2));
    UtAssert_BOOL_TRUE(SBN_Worker_IsJobPending(JobId1));
    UtAssert_BOOL_FALSE(SBN_Worker_IsJobPending(JobId2));

    UT_SetHandlerFunction(UT_KEY(OS_CondVarTimedWait), SBN_UT_Worker_ScheduleJobHandler, &Scheduled);
    UtAssert_VOIDCALL(SBN_Worker_GetAssignment(&JobId2, &Assignment));
    UtAssert_VOIDCALL(SBN_Worker_MarkJobComplete(JobId2));
    UtAssert_VOIDCALL(SBN_Worker_GetAssignment(&JobId2, &Assignment));
    UtAssert_VOIDCALL(SBN_Worker_MarkJobComplete(JobId2));

    /* A few more jobs in the future, Job 1 is still pending */
    UtAssert_UINT32_EQ(JobId1, SBN_WorkQueue.NumCompleted);
    UtAssert_BOOL_TRUE(SBN_Worker_IsJobPending(JobId1));
    UtAssert_VOIDCALL(SBN_Worker_MarkJobComplete(JobId1));

    /* This should advance the "NumCompleted" finally */
    UtAssert_VOIDCALL(SBN_Worker_GetAssignment(&JobId2, &Assignment));
    UtAssert_UINT32_EQ(JobId2, SBN_WorkQueue.NumCompleted);
    UtAssert_BOOL_TRUE(SBN_Worker_IsJobPending(JobId2));
    UtAssert_BOOL_FALSE(SBN_Worker_IsJobPending(JobId1));
}

static void UT_SBN_Worker_NetJobFunc(SBN_NetRecord_t *NetRec, SBN_BufferDesc_t *BufD, int32 MsgLim)
{
    UT_DEFAULT_IMPL(UT_SBN_Worker_NetJobFunc);
}

void Test_SBN_Worker_DispatchToNet(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_DispatchToNet(SBN_Worker_TaskCtxt_t *Ctxt, SBN_NetId_t NetId, SBN_Worker_NetJobFunc_t
     * HandlerFunc);
     */
    SBN_Worker_TaskCtxt_t Ctxt;
    SBN_NetId_t           NetId = SBN_AppData.NetRecords[0].NetId;

    UT_SetDefaultReturnValue(UT_KEY(SBN_LocateNetRecordByID), (UT_IntReturn_t)&SBN_AppData.NetRecords[0]);

    memset(&Ctxt, 0, sizeof(Ctxt));
    UtAssert_VOIDCALL(SBN_Worker_DispatchToNet(&Ctxt, NetId, UT_SBN_Worker_NetJobFunc));
    UtAssert_STUB_COUNT(UT_SBN_Worker_NetJobFunc, 1);

    UT_SetDeferredRetcode(UT_KEY(SBN_LocateNetRecordByID), 1, 0);
    UtAssert_VOIDCALL(SBN_Worker_DispatchToNet(&Ctxt, NetId, UT_SBN_Worker_NetJobFunc));
    UtAssert_STUB_COUNT(UT_SBN_Worker_NetJobFunc, 1);
}

static void UT_SBN_Worker_PeerJobFunc(SBN_PeerRecord_t *PeerRec, SBN_BufferDesc_t *BufD, int32 MsgLim)
{
    UT_DEFAULT_IMPL(UT_SBN_Worker_PeerJobFunc);
}

void Test_SBN_Worker_DispatchToPeer(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_DispatchToPeer(SBN_Worker_TaskCtxt_t *Ctxt, SBN_PeerId_t PeerId, SBN_Worker_PeerJobFunc_t
     * HandlerFunc);
     */
    SBN_Worker_TaskCtxt_t Ctxt;
    SBN_PeerId_t          PeerId = SBN_AppData.PeerRecords[0].PeerId;

    memset(&Ctxt, 0, sizeof(Ctxt));

    UT_SetDefaultReturnValue(UT_KEY(SBN_LocatePeerRecordByID), (UT_IntReturn_t)&SBN_AppData.PeerRecords[0]);

    UtAssert_VOIDCALL(SBN_Worker_DispatchToPeer(&Ctxt, PeerId, UT_SBN_Worker_PeerJobFunc));
    UtAssert_STUB_COUNT(UT_SBN_Worker_PeerJobFunc, 1);

    UT_SetDeferredRetcode(UT_KEY(SBN_LocatePeerRecordByID), 1, 0);
    UtAssert_VOIDCALL(SBN_Worker_DispatchToPeer(&Ctxt, PeerId, UT_SBN_Worker_PeerJobFunc));
    UtAssert_STUB_COUNT(UT_SBN_Worker_PeerJobFunc, 1);
}

void Test_SBN_Worker_DispatchAssignment(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_DispatchAssignment(SBN_Worker_TaskCtxt_t *Ctxt, const SBN_Worker_WorkItem_t *Assignment);
     */
    SBN_Worker_TaskCtxt_t Ctxt;
    SBN_Worker_WorkItem_t Assignment;

    memset(&Ctxt, 0, sizeof(Ctxt));
    memset(&Assignment, 0, sizeof(Assignment));

    UtAssert_VOIDCALL(SBN_Worker_DispatchAssignment(&Ctxt, &Assignment));

    Assignment.JobType = SBN_Worker_JobType_PEER_OUTBOUND;
    UtAssert_VOIDCALL(SBN_Worker_DispatchAssignment(&Ctxt, &Assignment));

    Assignment.JobType = SBN_Worker_JobType_PEER_INBOUND;
    UtAssert_VOIDCALL(SBN_Worker_DispatchAssignment(&Ctxt, &Assignment));

    Assignment.JobType = SBN_Worker_JobType_NET_INBOUND;
    UtAssert_VOIDCALL(SBN_Worker_DispatchAssignment(&Ctxt, &Assignment));
}

void Test_SBN_Worker_EntryPoint(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_EntryPoint(void);
     */

    UT_SetHandlerFunction(UT_KEY(OS_CondVarTimedWait),
                          SBN_UT_Worker_IncrementCountHandler,
                          (void *)&SBN_WorkQueue.NumPosted);

    SBN_WorkQueue.ShouldRun = true;
    UtAssert_VOIDCALL(SBN_Worker_EntryPoint());

    UT_ResetState(UT_KEY(OS_CondVarTimedWait));
    UT_SetHandlerFunction(UT_KEY(OS_CondVarTimedWait),
                          SBN_UT_Worker_IncrementCountHandler,
                          (void *)&SBN_WorkQueue.NumPosted);
    SBN_WorkQueue.ShouldExit = false;
    SBN_WorkQueue.ShouldRun  = false;
    UtAssert_VOIDCALL(SBN_Worker_EntryPoint());
}

void Test_SBN_Worker_Setup(void)
{
    START();

    /* Test Case For:
     *  SBN_Status_t SBN_Worker_Setup(void);
     */
    UtAssert_VOIDCALL(SBN_Worker_Setup());

    SBN_WorkQueue.NumWorkers = 0;
    UT_SetDeferredRetcode(UT_KEY(CFE_ES_CreateChildTask), 1, -1);
    UtAssert_VOIDCALL(SBN_Worker_Setup());
}

void Test_SBN_Worker_Shutdown(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_Shutdown(void);
     */
    SBN_WorkQueue.NumWorkers = SBN_PLATFORM_NUM_WORKER_TASKS;
    UtAssert_VOIDCALL(SBN_Worker_Shutdown());

    SBN_WorkQueue.NumWorkers = SBN_PLATFORM_NUM_WORKER_TASKS;
    ++SBN_WorkQueue.NumPosted;
    UT_SetHandlerFunction(UT_KEY(OS_CondVarSignal),
                          SBN_UT_Worker_IncrementCountHandler,
                          (void *)&SBN_WorkQueue.NumClaimed);
    UT_SetHandlerFunction(UT_KEY(OS_CondVarWait),
                          SBN_UT_Worker_IncrementCountHandler,
                          (void *)&SBN_WorkQueue.NumCompleted);
}

void Test_SBN_Worker_Pause(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_Pause(void);
     */
    UtAssert_VOIDCALL(SBN_Worker_Pause());

    ++SBN_WorkQueue.NumPosted;
    ++SBN_WorkQueue.NumClaimed;
    UT_SetHandlerFunction(UT_KEY(OS_CondVarWait),
                          SBN_UT_Worker_IncrementCountHandler,
                          (void *)&SBN_WorkQueue.NumCompleted);
    UtAssert_VOIDCALL(SBN_Worker_Pause());
}

void Test_SBN_Worker_Resume(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_Resume(void);
     */
    UtAssert_VOIDCALL(SBN_Worker_Resume());
}

void Test_SBN_Worker_ScheduleJob(void)
{
    START();

    /* Test Case For:
     *  bool SBN_Worker_ScheduleJob(uint32 *JobIdOut, const SBN_Worker_WorkItem_t *Job);
     */
    uint32                JobId;
    SBN_Worker_WorkItem_t Assignment;

    SBN_WorkQueue.ShouldRun = true;
    memset(&Assignment, 0, sizeof(Assignment));

    UtAssert_BOOL_TRUE(SBN_Worker_ScheduleJob(&JobId, &Assignment));
    UtAssert_UINT32_EQ(SBN_WorkQueue.NumPosted, SBN_WorkQueue.NumCompleted + 1);

    UtAssert_BOOL_TRUE(SBN_Worker_ScheduleJob(NULL, &Assignment));
    UtAssert_UINT32_EQ(SBN_WorkQueue.NumPosted, SBN_WorkQueue.NumCompleted + 2);

    SBN_WorkQueue.NumPosted += SBN_PLATFORM_WORKER_QUEUE_DEPTH - 2;
    UtAssert_BOOL_FALSE(SBN_Worker_ScheduleJob(&JobId, &Assignment));

    SBN_WorkQueue.NumClaimed   = SBN_WorkQueue.NumPosted;
    SBN_WorkQueue.NumCompleted = SBN_WorkQueue.NumPosted;
    SBN_WorkQueue.ShouldRun    = false;
    UtAssert_BOOL_FALSE(SBN_Worker_ScheduleJob(&JobId, &Assignment));
}

void Test_SBN_Worker_IsJobPending(void)
{
    START();

    /* Test Case For:
     *  bool SBN_Worker_IsJobPending(uint32 JobId);
     */
    uint32 JobId;

    JobId = -1;

    UtAssert_BOOL_FALSE(SBN_Worker_IsJobPending(JobId));
}

void Test_SBN_Worker_MarkJobComplete(void)
{
    START();

    /* Test Case For:
     *  void SBN_Worker_MarkJobComplete(uint32 JobId);
     */

    uint32                JobId;
    SBN_Worker_WorkItem_t WorkItem;

    /* Setup preconditions - schedule 1 job */
    SBN_WorkQueue.ShouldRun = true;
    memset(&WorkItem, 0, sizeof(WorkItem));
    WorkItem.JobType = SBN_Worker_JobType_NET_INBOUND;
    UtAssert_BOOL_TRUE(SBN_Worker_ScheduleJob(&JobId, &WorkItem));

    UtAssert_UINT32_EQ(JobId, SBN_WorkQueue.NumCompleted);
    UtAssert_BOOL_TRUE(SBN_Worker_IsJobPending(JobId));
    SBN_Worker_MarkJobComplete(JobId);
    UtAssert_BOOL_FALSE(SBN_Worker_IsJobPending(JobId));
}

void UT_Setup(void)
{
    memset(&SBN_WorkQueue, 0, sizeof(SBN_WorkQueue));
} /* end UT_Setup() */

void UT_TearDown(void)
{
} /* end UT_TearDown() */

void UtTest_Setup(void)
{
    ADD_TEST(SBN_Worker_GetAssignment);
    ADD_TEST(SBN_Worker_DispatchToNet);
    ADD_TEST(SBN_Worker_DispatchToPeer);
    ADD_TEST(SBN_Worker_DispatchAssignment);
    ADD_TEST(SBN_Worker_EntryPoint);
    ADD_TEST(SBN_Worker_Setup);
    ADD_TEST(SBN_Worker_Shutdown);
    ADD_TEST(SBN_Worker_Pause);
    ADD_TEST(SBN_Worker_Resume);
    ADD_TEST(SBN_Worker_ScheduleJob);
    ADD_TEST(SBN_Worker_IsJobPending);
    ADD_TEST(SBN_Worker_MarkJobComplete);
}
