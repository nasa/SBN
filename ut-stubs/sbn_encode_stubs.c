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

/**
 * @file
 *
 * Auto-Generated stub implementations for functions defined in sbn_encode header
 */

#include "sbn_encode.h"
#include "utgenstub.h"

void UT_DefaultHandler_SBN_Codec_PackAppMsgMetaData(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_PackPeerSubPayload(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_PackSbMsgHeader(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_PackSbMsgPayload(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_PackVersionPayload(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_UnpackAppMsgMetaData(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_UnpackPeerSubPayload(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_UnpackSbMsgHeader(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_UnpackSbMsgPayload(void *, UT_EntryKey_t, const UT_StubContext_t *);
void UT_DefaultHandler_SBN_Codec_UnpackVersionPayload(void *, UT_EntryKey_t, const UT_StubContext_t *);

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_GetTlmBuffer()
 * ----------------------------------------------------
 */
SBN_TlmBase_t *SBN_Codec_GetTlmBuffer(size_t MsgSize)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_GetTlmBuffer, SBN_TlmBase_t *);

    UT_GenStub_AddParam(SBN_Codec_GetTlmBuffer, size_t, MsgSize);

    UT_GenStub_Execute(SBN_Codec_GetTlmBuffer, Basic, NULL);

    return UT_GenStub_GetReturnValue(SBN_Codec_GetTlmBuffer, SBN_TlmBase_t *);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_PackAppMsgMetaData()
 * ----------------------------------------------------
 */
size_t SBN_Codec_PackAppMsgMetaData(void *OutMsg, size_t OutSize, const SBN_AppMsg_MetaData_t *InBuf)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_PackAppMsgMetaData, size_t);

    UT_GenStub_AddParam(SBN_Codec_PackAppMsgMetaData, void *, OutMsg);
    UT_GenStub_AddParam(SBN_Codec_PackAppMsgMetaData, size_t, OutSize);
    UT_GenStub_AddParam(SBN_Codec_PackAppMsgMetaData, const SBN_AppMsg_MetaData_t *, InBuf);

    UT_GenStub_Execute(SBN_Codec_PackAppMsgMetaData, Basic, UT_DefaultHandler_SBN_Codec_PackAppMsgMetaData);

    return UT_GenStub_GetReturnValue(SBN_Codec_PackAppMsgMetaData, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_PackPeerSubPayload()
 * ----------------------------------------------------
 */
size_t SBN_Codec_PackPeerSubPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_PeerSub_Payload_t *InputMsg)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_PackPeerSubPayload, size_t);

    UT_GenStub_AddParam(SBN_Codec_PackPeerSubPayload, void *, OutMsg);
    UT_GenStub_AddParam(SBN_Codec_PackPeerSubPayload, size_t, OutSize);
    UT_GenStub_AddParam(SBN_Codec_PackPeerSubPayload, const SBN_AppMsg_PeerSub_Payload_t *, InputMsg);

    UT_GenStub_Execute(SBN_Codec_PackPeerSubPayload, Basic, UT_DefaultHandler_SBN_Codec_PackPeerSubPayload);

    return UT_GenStub_GetReturnValue(SBN_Codec_PackPeerSubPayload, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_PackSbMsgHeader()
 * ----------------------------------------------------
 */
size_t SBN_Codec_PackSbMsgHeader(void *OutMsg, size_t OutSize, const CFE_MSG_Message_t *InputMsg)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_PackSbMsgHeader, size_t);

    UT_GenStub_AddParam(SBN_Codec_PackSbMsgHeader, void *, OutMsg);
    UT_GenStub_AddParam(SBN_Codec_PackSbMsgHeader, size_t, OutSize);
    UT_GenStub_AddParam(SBN_Codec_PackSbMsgHeader, const CFE_MSG_Message_t *, InputMsg);

    UT_GenStub_Execute(SBN_Codec_PackSbMsgHeader, Basic, UT_DefaultHandler_SBN_Codec_PackSbMsgHeader);

    return UT_GenStub_GetReturnValue(SBN_Codec_PackSbMsgHeader, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_PackSbMsgPayload()
 * ----------------------------------------------------
 */
size_t SBN_Codec_PackSbMsgPayload(void                    *PayloadPtr,
                                  size_t                   PayloadSize,
                                  const CFE_MSG_Message_t *MsgHdr,
                                  const CFE_SB_Buffer_t   *BufPtr)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_PackSbMsgPayload, size_t);

    UT_GenStub_AddParam(SBN_Codec_PackSbMsgPayload, void *, PayloadPtr);
    UT_GenStub_AddParam(SBN_Codec_PackSbMsgPayload, size_t, PayloadSize);
    UT_GenStub_AddParam(SBN_Codec_PackSbMsgPayload, const CFE_MSG_Message_t *, MsgHdr);
    UT_GenStub_AddParam(SBN_Codec_PackSbMsgPayload, const CFE_SB_Buffer_t *, BufPtr);

    UT_GenStub_Execute(SBN_Codec_PackSbMsgPayload, Basic, UT_DefaultHandler_SBN_Codec_PackSbMsgPayload);

    return UT_GenStub_GetReturnValue(SBN_Codec_PackSbMsgPayload, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_PackTlm()
 * ----------------------------------------------------
 */
CFE_SB_Buffer_t *SBN_Codec_PackTlm(const SBN_TlmBase_t *MsgPtr)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_PackTlm, CFE_SB_Buffer_t *);

    UT_GenStub_AddParam(SBN_Codec_PackTlm, const SBN_TlmBase_t *, MsgPtr);

    UT_GenStub_Execute(SBN_Codec_PackTlm, Basic, NULL);

    return UT_GenStub_GetReturnValue(SBN_Codec_PackTlm, CFE_SB_Buffer_t *);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_PackVersionPayload()
 * ----------------------------------------------------
 */
size_t SBN_Codec_PackVersionPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_Version_Payload_t *InputMsg)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_PackVersionPayload, size_t);

    UT_GenStub_AddParam(SBN_Codec_PackVersionPayload, void *, OutMsg);
    UT_GenStub_AddParam(SBN_Codec_PackVersionPayload, size_t, OutSize);
    UT_GenStub_AddParam(SBN_Codec_PackVersionPayload, const SBN_AppMsg_Version_Payload_t *, InputMsg);

    UT_GenStub_Execute(SBN_Codec_PackVersionPayload, Basic, UT_DefaultHandler_SBN_Codec_PackVersionPayload);

    return UT_GenStub_GetReturnValue(SBN_Codec_PackVersionPayload, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_ReleaseTlmBuffer()
 * ----------------------------------------------------
 */
void SBN_Codec_ReleaseTlmBuffer(SBN_TlmBase_t *MsgPtr)
{
    UT_GenStub_AddParam(SBN_Codec_ReleaseTlmBuffer, SBN_TlmBase_t *, MsgPtr);

    UT_GenStub_Execute(SBN_Codec_ReleaseTlmBuffer, Basic, NULL);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_UnpackAppMsgMetaData()
 * ----------------------------------------------------
 */
size_t SBN_Codec_UnpackAppMsgMetaData(SBN_AppMsg_MetaData_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_UnpackAppMsgMetaData, size_t);

    UT_GenStub_AddParam(SBN_Codec_UnpackAppMsgMetaData, SBN_AppMsg_MetaData_t *, OutBuf);
    UT_GenStub_AddParam(SBN_Codec_UnpackAppMsgMetaData, size_t, InputSize);
    UT_GenStub_AddParam(SBN_Codec_UnpackAppMsgMetaData, const void *, InputMsg);

    UT_GenStub_Execute(SBN_Codec_UnpackAppMsgMetaData, Basic, UT_DefaultHandler_SBN_Codec_UnpackAppMsgMetaData);

    return UT_GenStub_GetReturnValue(SBN_Codec_UnpackAppMsgMetaData, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_UnpackPeerSubPayload()
 * ----------------------------------------------------
 */
size_t SBN_Codec_UnpackPeerSubPayload(SBN_AppMsg_PeerSub_Payload_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_UnpackPeerSubPayload, size_t);

    UT_GenStub_AddParam(SBN_Codec_UnpackPeerSubPayload, SBN_AppMsg_PeerSub_Payload_t *, OutBuf);
    UT_GenStub_AddParam(SBN_Codec_UnpackPeerSubPayload, size_t, InputSize);
    UT_GenStub_AddParam(SBN_Codec_UnpackPeerSubPayload, const void *, InputMsg);

    UT_GenStub_Execute(SBN_Codec_UnpackPeerSubPayload, Basic, UT_DefaultHandler_SBN_Codec_UnpackPeerSubPayload);

    return UT_GenStub_GetReturnValue(SBN_Codec_UnpackPeerSubPayload, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_UnpackSbMsgHeader()
 * ----------------------------------------------------
 */
size_t SBN_Codec_UnpackSbMsgHeader(CFE_MSG_Message_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_UnpackSbMsgHeader, size_t);

    UT_GenStub_AddParam(SBN_Codec_UnpackSbMsgHeader, CFE_MSG_Message_t *, OutBuf);
    UT_GenStub_AddParam(SBN_Codec_UnpackSbMsgHeader, size_t, InputSize);
    UT_GenStub_AddParam(SBN_Codec_UnpackSbMsgHeader, const void *, InputMsg);

    UT_GenStub_Execute(SBN_Codec_UnpackSbMsgHeader, Basic, UT_DefaultHandler_SBN_Codec_UnpackSbMsgHeader);

    return UT_GenStub_GetReturnValue(SBN_Codec_UnpackSbMsgHeader, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_UnpackSbMsgPayload()
 * ----------------------------------------------------
 */
size_t SBN_Codec_UnpackSbMsgPayload(CFE_SB_Buffer_t        **OutBufPtr,
                                    const CFE_MSG_Message_t *MsgHdr,
                                    size_t                   PayloadSize,
                                    const void              *PayloadPtr)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_UnpackSbMsgPayload, size_t);

    UT_GenStub_AddParam(SBN_Codec_UnpackSbMsgPayload, CFE_SB_Buffer_t **, OutBufPtr);
    UT_GenStub_AddParam(SBN_Codec_UnpackSbMsgPayload, const CFE_MSG_Message_t *, MsgHdr);
    UT_GenStub_AddParam(SBN_Codec_UnpackSbMsgPayload, size_t, PayloadSize);
    UT_GenStub_AddParam(SBN_Codec_UnpackSbMsgPayload, const void *, PayloadPtr);

    UT_GenStub_Execute(SBN_Codec_UnpackSbMsgPayload, Basic, UT_DefaultHandler_SBN_Codec_UnpackSbMsgPayload);

    return UT_GenStub_GetReturnValue(SBN_Codec_UnpackSbMsgPayload, size_t);
}

/*
 * ----------------------------------------------------
 * Generated stub function for SBN_Codec_UnpackVersionPayload()
 * ----------------------------------------------------
 */
size_t SBN_Codec_UnpackVersionPayload(SBN_AppMsg_Version_Payload_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    UT_GenStub_SetupReturnBuffer(SBN_Codec_UnpackVersionPayload, size_t);

    UT_GenStub_AddParam(SBN_Codec_UnpackVersionPayload, SBN_AppMsg_Version_Payload_t *, OutBuf);
    UT_GenStub_AddParam(SBN_Codec_UnpackVersionPayload, size_t, InputSize);
    UT_GenStub_AddParam(SBN_Codec_UnpackVersionPayload, const void *, InputMsg);

    UT_GenStub_Execute(SBN_Codec_UnpackVersionPayload, Basic, UT_DefaultHandler_SBN_Codec_UnpackVersionPayload);

    return UT_GenStub_GetReturnValue(SBN_Codec_UnpackVersionPayload, size_t);
}
