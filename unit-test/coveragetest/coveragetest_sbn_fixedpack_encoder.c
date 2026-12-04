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
#include "sbn_encode.h"
#include "sbn_pack.h"

uint8 SBN_UT_Codec_PackBuf[SBN_MAX_PACKED_MSG_SZ];

union
{
    SBN_TlmBase_t       Base;
    SBN_HkTlm_t         HkTlm;
    SBN_HkNetTlm_t      HkNetTlm;
    SBN_HkPeerTlm_t     HkPeerTlm;
    SBN_HkMySubsTlm_t   HkMySubsTlm;
    SBN_HkPeerSubsTlm_t HkPeerSubsTlm;
} SBN_UT_Codec_TlmBuf;

void Test_SBN_Codec_GetTlmBuffer(void)
{
    /* Test Case For:
     * SBN_TlmBase_t *SBN_Codec_GetTlmBuffer(size_t MsgSize);
     */
    UtAssert_NOT_NULL(SBN_Codec_GetTlmBuffer(sizeof(SBN_TlmBase_t)));
    UtAssert_NULL(SBN_Codec_GetTlmBuffer(sizeof(SBN_UT_Codec_TlmBuf) + 10));
}

void Test_SBN_Codec_ReleaseTlmBuffer(void)
{
    /* Test Case For:
     * void SBN_Codec_ReleaseTlmBuffer(SBN_TlmBase_t *MsgPtr);
     */
    UtAssert_VOIDCALL(SBN_Codec_ReleaseTlmBuffer(NULL));
}

void Test_SBN_Codec_PackTlm(void)
{
    /* Test Case For:
     * CFE_SB_Buffer_t *SBN_Codec_PackTlm(const SBN_TlmBase_t *MsgPtr);
     */
    SBN_TlmBase_t *TlmBase;
    void          *BufPtr;

    BufPtr  = SBN_UT_Codec_PackBuf;
    TlmBase = &SBN_UT_Codec_TlmBuf.Base;
    memset(&SBN_UT_Codec_TlmBuf, 0, sizeof(SBN_UT_Codec_TlmBuf));
    UtAssert_NULL(SBN_Codec_PackTlm(TlmBase));

    /* No buffer */
    memset(&SBN_UT_Codec_TlmBuf, 0, sizeof(SBN_UT_Codec_TlmBuf));
    TlmBase->TlmId = SBN_HK_CC;
    UtAssert_NULL(SBN_Codec_PackTlm(TlmBase));

    /* valid cases for each TLM type */
    memset(&SBN_UT_Codec_TlmBuf, 0, sizeof(SBN_UT_Codec_TlmBuf));
    UT_SetDataBuffer(UT_KEY(CFE_SB_AllocateMessageBuffer), &BufPtr, sizeof(BufPtr), false);
    TlmBase->TlmId = SBN_HK_CC;
    UtAssert_NOT_NULL(SBN_Codec_PackTlm(TlmBase));

    memset(&SBN_UT_Codec_TlmBuf, 0, sizeof(SBN_UT_Codec_TlmBuf));
    UT_SetDataBuffer(UT_KEY(CFE_SB_AllocateMessageBuffer), &BufPtr, sizeof(BufPtr), false);
    TlmBase->TlmId = SBN_HK_NET_CC;
    UtAssert_NOT_NULL(SBN_Codec_PackTlm(TlmBase));

    memset(&SBN_UT_Codec_TlmBuf, 0, sizeof(SBN_UT_Codec_TlmBuf));
    UT_SetDataBuffer(UT_KEY(CFE_SB_AllocateMessageBuffer), &BufPtr, sizeof(BufPtr), false);
    TlmBase->TlmId = SBN_HK_PEER_CC;
    UtAssert_NOT_NULL(SBN_Codec_PackTlm(TlmBase));

    memset(&SBN_UT_Codec_TlmBuf, 0, sizeof(SBN_UT_Codec_TlmBuf));
    UT_SetDataBuffer(UT_KEY(CFE_SB_AllocateMessageBuffer), &BufPtr, sizeof(BufPtr), false);
    TlmBase->TlmId                                 = SBN_HK_MYSUBS_CC;
    SBN_UT_Codec_TlmBuf.HkMySubsTlm.Payload.SubCnt = 5;
    UtAssert_NOT_NULL(SBN_Codec_PackTlm(TlmBase));

    memset(&SBN_UT_Codec_TlmBuf, 0, sizeof(SBN_UT_Codec_TlmBuf));
    UT_SetDataBuffer(UT_KEY(CFE_SB_AllocateMessageBuffer), &BufPtr, sizeof(BufPtr), false);
    TlmBase->TlmId                                   = SBN_HK_PEERSUBS_CC;
    SBN_UT_Codec_TlmBuf.HkPeerSubsTlm.Payload.SubCnt = 5;
    UtAssert_NOT_NULL(SBN_Codec_PackTlm(TlmBase));
}

void Test_SBN_Codec_UnpackAppMsgMetaData(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_UnpackAppMsgMetaData(SBN_AppMsg_MetaData_t *OutBuf, size_t InputSize, const void *InputMsg);
     */
    uint8                 NetBuf[SBN_PACKED_HDR_SZ + 16];
    SBN_AppMsg_MetaData_t Buf;

    memset(NetBuf, 0, sizeof(NetBuf));

    UtAssert_EQ(size_t, SBN_Codec_UnpackAppMsgMetaData(&Buf, sizeof(NetBuf), NetBuf), SBN_PACKED_HDR_SZ);
}

void Test_SBN_Codec_UnpackVersionPayload(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_UnpackVersionPayload(SBN_AppMsg_Version_Payload_t *OutBuf, size_t InputSize, const void
     * *InputMsg);
     */
    uint8                        NetBuf[SBN_PACKED_HDR_SZ + 16];
    SBN_AppMsg_Version_Payload_t Buf;

    memset(NetBuf, 0, sizeof(NetBuf));

    UtAssert_EQ(size_t, SBN_Codec_UnpackVersionPayload(&Buf, sizeof(NetBuf), NetBuf), 1);
}

void Test_SBN_Codec_UnpackPeerSubPayload(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_UnpackPeerSubPayload(SBN_AppMsg_PeerSub_Payload_t *OutBuf, size_t InputSize, const void
     * *InputMsg);
     */
    uint8                        NetBuf[SBN_PACKED_SUB_SZ];
    SBN_AppMsg_PeerSub_Payload_t Buf;
    size_t                       ExpectedPackSz;
    uint16                       SubCnt;

    memset(NetBuf, 0, sizeof(NetBuf));

    SubCnt = SBN_MISSION_MAX_SUBS_PER_PEER + 1;
    UT_SetDataBuffer(UT_KEY(SBN_Unpack_UInt16), &SubCnt, sizeof(SubCnt), false);
    ExpectedPackSz = sizeof(SBN_AppMsg_PeerSub_Info_t)
                     + ((sizeof(CFE_SB_MsgId_t) + sizeof(CFE_SB_Qos_t)) * SBN_MISSION_MAX_SUBS_PER_PEER);

    UtAssert_EQ(size_t, SBN_Codec_UnpackPeerSubPayload(&Buf, sizeof(NetBuf), NetBuf), ExpectedPackSz);

    SubCnt = SBN_MISSION_MAX_SUBS_PER_PEER - 1;
    UT_SetDataBuffer(UT_KEY(SBN_Unpack_UInt16), &SubCnt, sizeof(SubCnt), false);

    UtAssert_EQ(size_t,
                SBN_Codec_UnpackPeerSubPayload(&Buf, sizeof(SBN_AppMsg_PeerSub_Info_t), NetBuf),
                sizeof(SBN_AppMsg_PeerSub_Info_t));
}

void Test_SBN_Codec_UnpackSbMsgHeader(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_UnpackSbMsgHeader(CFE_MSG_Message_t *OutBuf, size_t InputSize, const void *InputMsg);
     */
    uint8             NetBuf[256];
    CFE_MSG_Message_t Buf;

    memset(NetBuf, 0, sizeof(NetBuf));

    UtAssert_EQ(size_t, SBN_Codec_UnpackSbMsgHeader(&Buf, sizeof(NetBuf), NetBuf), sizeof(CFE_MSG_Message_t));
}

void Test_SBN_Codec_UnpackSbMsgPayload(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_UnpackSbMsgPayload(CFE_SB_Buffer_t **OutBufPtr, const CFE_MSG_Message_t *MsgHdr, size_t
     * PayloadSize, const void *PayloadPtr);
     */
    uint8             NetBuf[256];
    CFE_SB_Buffer_t   SbBuf;
    CFE_SB_Buffer_t  *OutBuf;
    CFE_MSG_Message_t MsgHdr;
    CFE_MSG_Size_t    MsgSz;

    memset(NetBuf, 0xAA, sizeof(NetBuf));
    memset(&MsgHdr, 0, sizeof(MsgHdr));

    MsgSz = sizeof(SbBuf);
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetSize), &MsgSz, sizeof(MsgSz), false);
    OutBuf = &SbBuf;
    UT_SetDataBuffer(UT_KEY(CFE_SB_AllocateMessageBuffer), &OutBuf, sizeof(OutBuf), true);

    OutBuf = NULL;
    UtAssert_EQ(size_t,
                SBN_Codec_UnpackSbMsgPayload(&OutBuf, &MsgHdr, sizeof(NetBuf), NetBuf),
                sizeof(SbBuf) - sizeof(CFE_MSG_Message_t));
    UtAssert_ADDRESS_EQ(OutBuf, &SbBuf);

    /* Bad Size: too small */
    MsgSz = sizeof(CFE_MSG_Message_t) - 1;
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetSize), &MsgSz, sizeof(MsgSz), false);
    UtAssert_EQ(size_t, SBN_Codec_UnpackSbMsgPayload(&OutBuf, &MsgHdr, sizeof(NetBuf), NetBuf), 0);

    /* Bad Size: too big */
    MsgSz = sizeof(NetBuf) + sizeof(CFE_MSG_Message_t) + 1;
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetSize), &MsgSz, sizeof(MsgSz), false);
    OutBuf = &SbBuf;
    UT_SetDataBuffer(UT_KEY(CFE_SB_AllocateMessageBuffer), &OutBuf, sizeof(OutBuf), true);
    OutBuf = NULL;
    UtAssert_EQ(size_t, SBN_Codec_UnpackSbMsgPayload(&OutBuf, &MsgHdr, sizeof(NetBuf), NetBuf), 0);
    UtAssert_ADDRESS_EQ(OutBuf, &SbBuf);
}

void Test_SBN_Codec_PackAppMsgMetaData(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_PackAppMsgMetaData(void *OutMsg, size_t OutSize, const SBN_AppMsg_MetaData_t *InBuf);
     */
    uint8                 NetBuf[SBN_PACKED_HDR_SZ + 16];
    SBN_AppMsg_MetaData_t Buf;

    memset(&Buf, 0, sizeof(Buf));

    UtAssert_EQ(size_t, SBN_Codec_PackAppMsgMetaData(NetBuf, sizeof(NetBuf), &Buf), SBN_PACKED_HDR_SZ);
}

void Test_SBN_Codec_PackVersionPayload(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_PackVersionPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_Version_Payload_t *InputMsg);
     */
    uint8                        NetBuf[SBN_PACKED_HDR_SZ + 16];
    SBN_AppMsg_Version_Payload_t Buf;

    memset(&Buf, 0, sizeof(Buf));

    UtAssert_EQ(size_t, SBN_Codec_PackVersionPayload(NetBuf, sizeof(NetBuf), &Buf), 1);
}

void Test_SBN_Codec_PackPeerSubPayload(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_PackPeerSubPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_PeerSub_Payload_t *InputMsg);
     */
    uint8                        NetBuf[SBN_PACKED_SUB_SZ];
    SBN_AppMsg_PeerSub_Payload_t Buf;
    size_t                       ExpectedPackSz;

    memset(&Buf, 0, sizeof(Buf));
    Buf.Info.SubCnt = SBN_MISSION_MAX_SUBS_PER_PEER;
    ExpectedPackSz =
        sizeof(SBN_AppMsg_PeerSub_Info_t) + ((sizeof(CFE_SB_MsgId_t) + sizeof(CFE_SB_Qos_t)) * Buf.Info.SubCnt);

    UtAssert_EQ(size_t, SBN_Codec_PackPeerSubPayload(NetBuf, sizeof(NetBuf), &Buf), ExpectedPackSz);
    UtAssert_EQ(size_t,
                SBN_Codec_PackPeerSubPayload(NetBuf, sizeof(SBN_AppMsg_PeerSub_Info_t), &Buf),
                sizeof(SBN_AppMsg_PeerSub_Info_t));
}

void Test_SBN_Codec_PackSbMsgHeader(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_PackSbMsgHeader(void *OutMsg, size_t OutSize, const CFE_MSG_Message_t *InputMsg);
     */
    uint8             NetBuf[256];
    CFE_MSG_Message_t Buf;

    memset(&Buf, 0, sizeof(Buf));

    UtAssert_EQ(size_t, SBN_Codec_PackSbMsgHeader(NetBuf, sizeof(NetBuf), &Buf), sizeof(CFE_MSG_Message_t));
}

void Test_SBN_Codec_PackSbMsgPayload(void)
{
    /*
     * Test Case For:
     * size_t SBN_Codec_PackSbMsgPayload(void *PayloadPtr, size_t PayloadSize, const CFE_MSG_Message_t *MsgHdr, const
     * CFE_SB_Buffer_t *BufPtr);
     */
    uint8             NetBuf[256];
    CFE_SB_Buffer_t   Buf;
    CFE_MSG_Message_t MsgHdr;
    CFE_MSG_Size_t    MsgSz;

    memset(&Buf, 0xAA, sizeof(Buf));
    memset(&MsgHdr, 0xBB, sizeof(MsgHdr));

    MsgSz = sizeof(Buf);
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetSize), &MsgSz, sizeof(MsgSz), false);

    UtAssert_EQ(size_t,
                SBN_Codec_PackSbMsgPayload(NetBuf, sizeof(NetBuf), &MsgHdr, &Buf),
                sizeof(Buf) - sizeof(CFE_MSG_Message_t));
    UtAssert_UINT8_EQ(NetBuf[0], 0xAA);

    /* Failed, too small */
    MsgSz = sizeof(MsgHdr) - 1;
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetSize), &MsgSz, sizeof(MsgSz), false);

    UtAssert_EQ(size_t, SBN_Codec_PackSbMsgPayload(NetBuf, sizeof(NetBuf), &MsgHdr, &Buf), 0);

    /* Failed, too big */
    MsgSz = sizeof(MsgHdr) + sizeof(NetBuf) + 1;
    UT_SetDataBuffer(UT_KEY(CFE_MSG_GetSize), &MsgSz, sizeof(MsgSz), false);

    UtAssert_EQ(size_t, SBN_Codec_PackSbMsgPayload(NetBuf, sizeof(NetBuf), &MsgHdr, &Buf), 0);
}

void UT_Setup(void)
{
} /* end UT_Setup() */

void UT_TearDown(void)
{
} /* end UT_TearDown() */

void UtTest_Setup(void)
{
    ADD_TEST(SBN_Codec_GetTlmBuffer);
    ADD_TEST(SBN_Codec_ReleaseTlmBuffer);
    ADD_TEST(SBN_Codec_PackTlm);
    ADD_TEST(SBN_Codec_UnpackAppMsgMetaData);
    ADD_TEST(SBN_Codec_UnpackVersionPayload);
    ADD_TEST(SBN_Codec_UnpackPeerSubPayload);
    ADD_TEST(SBN_Codec_UnpackSbMsgHeader);
    ADD_TEST(SBN_Codec_UnpackSbMsgPayload);
    ADD_TEST(SBN_Codec_PackAppMsgMetaData);
    ADD_TEST(SBN_Codec_PackVersionPayload);
    ADD_TEST(SBN_Codec_PackPeerSubPayload);
    ADD_TEST(SBN_Codec_PackSbMsgHeader);
    ADD_TEST(SBN_Codec_PackSbMsgPayload);
}
