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
** File: sbn_stubs.c
**
** Purpose:
** Stubs for SBN functions so that modules can be tested.
*/

#include <string.h> /* for memcpy */

#include "sbn_stubs.h"
#include "utstubs.h"
#include "sbn_encode.h"

static void UT_SBN_Codec_GenericUnpackHandler(void                   *OutBuf,
                                              size_t                  OutSz,
                                              size_t                  InSz,
                                              UT_EntryKey_t           FuncKey,
                                              const UT_StubContext_t *Context)
{
    int32 Status;

    if (OutSz > InSz)
    {
        OutSz = InSz;
    }

    if (!UT_Stub_GetInt32StatusCode(Context, &Status))
    {
        UT_Stub_SetReturnValue(FuncKey, OutSz);
        Status = 1;
    }

    if (OutBuf != NULL && Status > 0)
    {
        if (UT_Stub_CopyToLocal(FuncKey, OutBuf, OutSz) < OutSz)
        {
            memset(OutBuf, 0, OutSz);
        }
    }
}

static void UT_SBN_Codec_GenericPackHandler(void                   *OutBuf,
                                            size_t                  OutSz,
                                            const void             *InBuf,
                                            size_t                  InSz,
                                            UT_EntryKey_t           FuncKey,
                                            const UT_StubContext_t *Context)
{
    int32 Status;

    if (OutSz > InSz)
    {
        OutSz = InSz;
    }

    if (!UT_Stub_GetInt32StatusCode(Context, &Status))
    {
        UT_Stub_SetReturnValue(FuncKey, OutSz);
        Status = 1;
    }
    else if (Status > 0 && OutSz > Status)
    {
        OutSz = Status;
    }

    if (OutBuf != NULL && Status > 0 && OutSz > 0)
    {
        if (UT_Stub_CopyToLocal(FuncKey, OutBuf, OutSz) < OutSz && InBuf != NULL)
        {
            memcpy(OutBuf, InBuf, OutSz);
        }
    }
}

void UT_DefaultHandler_SBN_Codec_UnpackAppMsgMetaData(void                   *UserObj,
                                                      UT_EntryKey_t           FuncKey,
                                                      const UT_StubContext_t *Context)
{
    SBN_AppMsg_MetaData_t *OutBuf    = UT_Hook_GetArgValueByName(Context, "OutBuf", SBN_AppMsg_MetaData_t *);
    size_t                 InputSize = UT_Hook_GetArgValueByName(Context, "InputSize", size_t);
    UT_SBN_Codec_GenericUnpackHandler(OutBuf, sizeof(*OutBuf), InputSize, FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_UnpackVersionPayload(void                   *UserObj,
                                                      UT_EntryKey_t           FuncKey,
                                                      const UT_StubContext_t *Context)
{
    SBN_AppMsg_Version_Payload_t *OutBuf = UT_Hook_GetArgValueByName(Context, "OutBuf", SBN_AppMsg_Version_Payload_t *);
    size_t                        InputSize = UT_Hook_GetArgValueByName(Context, "InputSize", size_t);
    UT_SBN_Codec_GenericUnpackHandler(OutBuf, sizeof(*OutBuf), InputSize, FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_UnpackPeerSubPayload(void                   *UserObj,
                                                      UT_EntryKey_t           FuncKey,
                                                      const UT_StubContext_t *Context)
{
    SBN_AppMsg_PeerSub_Payload_t *OutBuf = UT_Hook_GetArgValueByName(Context, "OutBuf", SBN_AppMsg_PeerSub_Payload_t *);
    size_t                        InputSize = UT_Hook_GetArgValueByName(Context, "InputSize", size_t);
    UT_SBN_Codec_GenericUnpackHandler(OutBuf, sizeof(*OutBuf), InputSize, FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_UnpackSbMsgHeader(void                   *UserObj,
                                                   UT_EntryKey_t           FuncKey,
                                                   const UT_StubContext_t *Context)
{
    CFE_MSG_Message_t *OutBuf    = UT_Hook_GetArgValueByName(Context, "OutBuf", CFE_MSG_Message_t *);
    size_t             InputSize = UT_Hook_GetArgValueByName(Context, "InputSize", size_t);
    UT_SBN_Codec_GenericUnpackHandler(OutBuf, sizeof(*OutBuf), InputSize, FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_UnpackSbMsgPayload(void                   *UserObj,
                                                    UT_EntryKey_t           FuncKey,
                                                    const UT_StubContext_t *Context)
{
    CFE_SB_Buffer_t **OutBufPtr   = UT_Hook_GetArgValueByName(Context, "OutBufPtr", CFE_SB_Buffer_t **);
    size_t            PayloadSize = UT_Hook_GetArgValueByName(Context, "PayloadSize", size_t);
    int32             Status;

    static union
    {
        CFE_SB_Buffer_t SbBuf;
        uint8           Data[CFE_MISSION_SB_MAX_SB_MSG_SIZE];
    } UtBuf;

    if (!UT_Stub_GetInt32StatusCode(Context, &Status))
    {
        UT_Stub_SetReturnValue(FuncKey, PayloadSize);
        Status = 1;
    }

    if (OutBufPtr != NULL && UT_Stub_CopyToLocal(FuncKey, OutBufPtr, sizeof(*OutBufPtr)) < sizeof(*OutBufPtr))
    {
        *OutBufPtr = &UtBuf.SbBuf;
    }
}

void UT_DefaultHandler_SBN_Codec_PackAppMsgMetaData(void                   *UserObj,
                                                    UT_EntryKey_t           FuncKey,
                                                    const UT_StubContext_t *Context)
{
    const SBN_AppMsg_MetaData_t *InBuf   = UT_Hook_GetArgValueByName(Context, "InBuf", const SBN_AppMsg_MetaData_t *);
    void                        *OutMsg  = UT_Hook_GetArgValueByName(Context, "OutMsg", void *);
    size_t                       OutSize = UT_Hook_GetArgValueByName(Context, "OutSize", size_t);

    UT_SBN_Codec_GenericPackHandler(OutMsg, OutSize, InBuf, sizeof(*InBuf), FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_PackVersionPayload(void                   *UserObj,
                                                    UT_EntryKey_t           FuncKey,
                                                    const UT_StubContext_t *Context)
{
    const SBN_AppMsg_Version_Payload_t *InputMsg =
        UT_Hook_GetArgValueByName(Context, "InputMsg", const SBN_AppMsg_Version_Payload_t *);
    void  *OutMsg  = UT_Hook_GetArgValueByName(Context, "OutMsg", void *);
    size_t OutSize = UT_Hook_GetArgValueByName(Context, "OutSize", size_t);

    UT_SBN_Codec_GenericPackHandler(OutMsg, OutSize, InputMsg, sizeof(*InputMsg), FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_PackPeerSubPayload(void                   *UserObj,
                                                    UT_EntryKey_t           FuncKey,
                                                    const UT_StubContext_t *Context)
{
    const SBN_AppMsg_PeerSub_Payload_t *InputMsg =
        UT_Hook_GetArgValueByName(Context, "InputMsg", const SBN_AppMsg_PeerSub_Payload_t *);
    void  *OutMsg  = UT_Hook_GetArgValueByName(Context, "OutMsg", void *);
    size_t OutSize = UT_Hook_GetArgValueByName(Context, "OutSize", size_t);

    UT_SBN_Codec_GenericPackHandler(OutMsg, OutSize, InputMsg, sizeof(*InputMsg), FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_PackSbMsgHeader(void *UserObj, UT_EntryKey_t FuncKey, const UT_StubContext_t *Context)
{
    const CFE_MSG_Message_t *InputMsg = UT_Hook_GetArgValueByName(Context, "InputMsg", const CFE_MSG_Message_t *);
    void                    *OutMsg   = UT_Hook_GetArgValueByName(Context, "OutMsg", void *);
    size_t                   OutSize  = UT_Hook_GetArgValueByName(Context, "OutSize", size_t);

    UT_SBN_Codec_GenericPackHandler(OutMsg, OutSize, InputMsg, sizeof(*InputMsg), FuncKey, Context);
}

void UT_DefaultHandler_SBN_Codec_PackSbMsgPayload(void *UserObj, UT_EntryKey_t FuncKey, const UT_StubContext_t *Context)
{
    void  *PayloadPtr  = UT_Hook_GetArgValueByName(Context, "PayloadPtr", void *);
    size_t PayloadSize = UT_Hook_GetArgValueByName(Context, "PayloadSize", size_t);

    UT_SBN_Codec_GenericPackHandler(PayloadPtr, PayloadSize, "x", 1, FuncKey, Context);
}
