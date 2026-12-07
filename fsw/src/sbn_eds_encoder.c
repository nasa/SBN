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

#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#include "sbn_app.h"
#include "sbn_error.h"
#include "sbn_encode.h"

#include "cfe_config.h"

#include "edslib_global.h"
#include "edslib_datatypedb.h"
#include "edslib_intfdb.h"
#include "cfe_missionlib_api.h"
#include "cfe_missionlib_runtime.h"
#include "cfe_mission_eds_parameters.h"
#include "cfe_mission_eds_interface_parameters.h"
#include "cfe_hdr_eds_datatypes.h"

/*
 * For the EDS implementation of the packing/unpacking it is very
 * simple.  In the EDS model everything on the software bus is in
 * the native format, so no packing is done here at all.  If the
 * message gets sent outside the current processor, it will be encoded
 * at that point.
 */

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
SBN_TlmBase_t *SBN_Codec_GetTlmBuffer(size_t MsgSize)
{
    /* In EDS we can just directly use an SB buffer */
    return (SBN_TlmBase_t *)CFE_SB_AllocateMessageBuffer(MsgSize);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
void SBN_Codec_ReleaseTlmBuffer(SBN_TlmBase_t *TlmBuf)
{
    /* As this was obtained from the SB pool, it needs to be returned to the pool */
    CFE_SB_ReleaseMessageBuffer((CFE_SB_Buffer_t *)TlmBuf);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
CFE_SB_Buffer_t *SBN_Codec_PackTlm(const SBN_TlmBase_t *MsgPtr)
{
    /* Nothing to do here - Just pass it through */
    return (CFE_SB_Buffer_t *)MsgPtr;
}

/*
 * ---------------------------------------
 * Helper funciton: Unpacks a single structure object using EDS
 * ---------------------------------------
 */
size_t SBN_Codec_EdsUnpackObject(EdsLib_Id_t EdsId, void *OutBuf, size_t OutSize, const void *InBuf, size_t InSize)
{
    int32             EdsStatus;
    EdsLib_SizeInfo_t MaxSize;
    EdsLib_SizeInfo_t ProcessedSize;

    const EdsLib_DatabaseObject_t *EDS_DB = CFE_Config_GetObjPointer(CFE_CONFIGID_MISSION_EDS_DB);

    MaxSize.Bits  = EdsLib_OCTETS_TO_BITS(InSize);
    MaxSize.Bytes = OutSize;

    memset(&ProcessedSize, 0, sizeof(ProcessedSize));

    EdsStatus = EdsLib_DataTypeDB_UnpackPartialObjectVarSize(EDS_DB, &EdsId, OutBuf, InBuf, &MaxSize, &ProcessedSize);

    if (EdsStatus != EDSLIB_SUCCESS)
    {
        memset(&ProcessedSize, 0, sizeof(ProcessedSize));
    }

    return EdsLib_BITS_TO_OCTETS(ProcessedSize.Bits);
}

/*
 * ---------------------------------------
 * Helper funciton: Packs a single structure object using EDS
 * ---------------------------------------
 */
size_t SBN_Codec_EdsPackObject(EdsLib_Id_t EdsId, void *OutBuf, size_t OutSize, const void *InBuf, size_t InSize)
{
    int32             EdsStatus;
    EdsLib_SizeInfo_t MaxSize;
    EdsLib_SizeInfo_t ProcessedSize;

    const EdsLib_DatabaseObject_t *EDS_DB = CFE_Config_GetObjPointer(CFE_CONFIGID_MISSION_EDS_DB);

    MaxSize.Bits  = EdsLib_OCTETS_TO_BITS(OutSize);
    MaxSize.Bytes = InSize;

    memset(&ProcessedSize, 0, sizeof(ProcessedSize));

    EdsStatus = EdsLib_DataTypeDB_PackPartialObjectVarSize(EDS_DB, &EdsId, OutBuf, InBuf, &MaxSize, &ProcessedSize);

    if (EdsStatus != EDSLIB_SUCCESS)
    {
        memset(&ProcessedSize, 0, sizeof(ProcessedSize));
    }

    return EdsLib_BITS_TO_OCTETS(ProcessedSize.Bits);
}

/*
 * ---------------------------------------
 * Decodes the header from the incoming message
 * All incoming messages _MUST_ have the standard command header, even if
 * the app the command is associated with is not in EDS.
 * ---------------------------------------
 */
size_t SBN_Codec_UnpackSbMsgHeader(CFE_MSG_Message_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    EdsLib_Id_t EdsId;

    EdsId = EDSLIB_MAKE_ID(EDS_INDEX(CFE_HDR), EdsContainer_CFE_HDR_Message_DATADICTIONARY);

    /* Packet is in external wire-format byte order - unpack it and copy */
    return SBN_Codec_EdsUnpackObject(EdsId, OutBuf, sizeof(*OutBuf), InputMsg, InputSize);
}

/*
 * ---------------------------------------
 * Helper function: Find the EDS identifier and size for the msg based on the header
 * This will set the output to the invalid EDS ID if the no mapping exists
 * ---------------------------------------
 */
void SBN_Codec_EdsLookupMsgId(const CFE_MSG_Message_t *MsgHdr, EdsLib_Id_t *EdsIdOut, EdsLib_SizeInfo_t *MaxSizeOut)
{
    union
    {
        CFE_SB_Listener_Component_t  Listener;
        CFE_SB_Publisher_Component_t Publisher;
    } Params;
    EdsLib_Id_t                           MsgEdsId;
    EdsLib_Id_t                           CmdEdsId;
    EdsLib_DataTypeDB_DerivedTypeInfo_t   MsgInfo;
    CFE_SB_SoftwareBus_PubSub_Interface_t PubSubParams;
    CFE_MissionLib_TopicInfo_t            TopicInfo;
    CFE_MSG_Type_t                        MsgType;
    int32                                 EdsStatus;
    uint16                                TopicId;

    const EdsLib_DatabaseObject_t                *EDS_DB = CFE_Config_GetObjPointer(CFE_CONFIGID_MISSION_EDS_DB);
    const CFE_MissionLib_SoftwareBus_Interface_t *SBDB   = CFE_Config_GetObjPointer(CFE_CONFIGID_MISSION_SBINTF_DB);

    /* Now need to determine the type for the rest of the payload */
    CFE_MSG_GetType(MsgHdr, &MsgType);
    CFE_MissionLib_Get_PubSub_Parameters(&PubSubParams, &MsgHdr->BaseMsg);

    if (MsgType == CFE_MSG_Type_Cmd)
    {
        CFE_MissionLib_UnmapListenerComponent(&Params.Listener, &PubSubParams);

        CmdEdsId = EDSLIB_INTF_ID(EDS_INDEX(CFE_SB), EdsCommand_CFE_SB_Telecommand_indication_DECLARATION);
        TopicId  = Params.Listener.Telecommand.TopicId;
    }
    else if (MsgType == CFE_MSG_Type_Tlm)
    {
        CFE_MissionLib_UnmapPublisherComponent(&Params.Publisher, &PubSubParams);

        CmdEdsId = EDSLIB_INTF_ID(EDS_INDEX(CFE_SB), EdsCommand_CFE_SB_Telemetry_indication_DECLARATION);
        TopicId  = Params.Publisher.Telemetry.TopicId;
    }
    else
    {
        /* Invalid TopicID - OK to call APIs with this, it will fail predictably */
        TopicId = 0;
    }

    /* This determines if there is an EDS mapping for the messge topic */
    EdsStatus = CFE_MissionLib_GetTopicInfo(SBDB, TopicId, &TopicInfo);
    if (EdsStatus != CFE_MISSIONLIB_SUCCESS)
    {
        EdsStatus = EDSLIB_FAILURE; /* pedantic - make sure its not EDSLIB_SUCCESS */
    }
    else
    {
        EdsStatus = EdsLib_IntfDB_FindAllArgumentTypes(EDS_DB, CmdEdsId, TopicInfo.ParentIntfId, &MsgEdsId, 1);
        if (EdsStatus != EDSLIB_SUCCESS)
        {
            OS_printf("EdsLib_IntfDB_FindAllArgumentTypes(): %d\n", (int)EdsStatus);
        }
        else
        {
            /* Many SB messages utilize a base type, we need to allocate for any possible derived type */
            EdsStatus = EdsLib_DataTypeDB_GetDerivedInfo(EDS_DB, MsgEdsId, &MsgInfo);
            if (EdsStatus != EDSLIB_SUCCESS)
            {
                OS_printf("EdsLib_DataTypeDB_GetDerivedInfo(): %d\n", (int)EdsStatus);
            }
        }
    }

    if (EdsStatus == EDSLIB_SUCCESS)
    {
        /* valid outputs */
        *EdsIdOut   = MsgEdsId;
        *MaxSizeOut = MsgInfo.MaxSize;
    }
    else
    {
        /* invalid outputs */
        *EdsIdOut = EDSLIB_ID_INVALID;
        memset(MaxSizeOut, 0, sizeof(*MaxSizeOut));
    }
}

/*
 * ---------------------------------------
 * In an EDS configuration - the data from the network is encoded
 * and this function translates the intermediate buffer content
 * to an instance of the CFE_SB_Buffer_t that can be sent to SB.
 * ---------------------------------------
 */
size_t SBN_Codec_UnpackSbMsgPayload(CFE_SB_Buffer_t        **OutBufPtr,
                                    const CFE_MSG_Message_t *MsgHdr,
                                    size_t                   PayloadSize,
                                    const void              *PayloadPtr)
{
    EdsLib_DataTypeDB_TypeInfo_t   HdrInfo;
    EdsLib_Id_t                    HdrEdsId;
    EdsLib_Id_t                    MsgEdsId;
    CFE_SB_Buffer_t               *SbBufPtr;
    EdsLib_SizeInfo_t              MsgMaxSize;
    int32                          EdsStatus;
    EdsLib_SizeInfo_t              ProcessedSize;
    size_t                         UnpackSz;
    const uint8                   *MsgStart;
    const EdsLib_DatabaseObject_t *EDS_DB = CFE_Config_GetObjPointer(CFE_CONFIGID_MISSION_EDS_DB);

    memset(&MsgMaxSize, 0, sizeof(MsgMaxSize));
    MsgEdsId  = EDSLIB_ID_INVALID;
    EdsStatus = EDSLIB_FAILURE; /* placeholder */

    /* We always have a definition for the header, even in pass through */
    /* The important thing here is to get the size in bits */
    HdrEdsId = EDSLIB_MAKE_ID(EDS_INDEX(CFE_HDR), EdsContainer_CFE_HDR_Message_DATADICTIONARY);
    EdsLib_DataTypeDB_GetTypeInfo(EDS_DB, HdrEdsId, &HdrInfo);

    /* Assume the header data has already been processed/decoded */
    ProcessedSize = HdrInfo.Size;

    /* Check if an EDS definition exists.  This always sets the output. */
    SBN_Codec_EdsLookupMsgId(MsgHdr, &MsgEdsId, &MsgMaxSize);

    /* If we were able to identify an EDS-defined type, use it for decode */
    if (!EdsLib_Is_Valid(MsgEdsId) && !SBN_AppData.BlockPassthrough)
    {
        /* NOTE: this adjusts for the difference between encoded and decoded header sizes. */
        MsgMaxSize.Bits  = HdrInfo.Size.Bits + EdsLib_OCTETS_TO_BITS(PayloadSize);
        MsgMaxSize.Bytes = HdrInfo.Size.Bytes + PayloadSize;
    }

    if (MsgMaxSize.Bytes > HdrInfo.Size.Bytes)
    {
        SbBufPtr = CFE_SB_AllocateMessageBuffer(MsgMaxSize.Bytes);
    }
    else
    {
        SbBufPtr = NULL;
    }

    if (SbBufPtr != NULL)
    {
        /* copy the pre-decoded header into the buffer verbatim */
        memcpy(&SbBufPtr->Msg, MsgHdr, HdrInfo.Size.Bytes);

        if (EdsLib_Is_Valid(MsgEdsId))
        {
            /* Use EDS to copy the message payload content */

            /* The pointer passed in refers to the payload (after the header) but the EDS
             * decoding library needs to look at the header - so we locate the pointer to
             * the original header data.  Note that EdsLib will not re-decode the header,
             * it just looks at the decoded data.  The pointers just have to be consistent,
             * i.e. the native ptr refers to the start of the message, so the packed ptr
             * must also point to the start of the message. */
            MsgStart  = PayloadPtr;
            MsgStart -= EdsLib_BITS_TO_OCTETS(ProcessedSize.Bits);

            /* Note, this is invoked even if the message is already fully decoded, as it also serves
             * to identify the message and check against defined constraints.
             * For example, on the SBN_CMD interface, the previous lookup would have
             * yielded the EdsId of SBN/CommandBase, but this will update the EdsId
             * to e.g. SBN/NoopCmd (with NoopCmd being the same size as CommandBase) */
            EdsStatus = EdsLib_DataTypeDB_UnpackPartialObjectVarSize(EDS_DB,
                                                                     &MsgEdsId,
                                                                     SbBufPtr->RawData,
                                                                     MsgStart,
                                                                     &MsgMaxSize,
                                                                     &ProcessedSize);

            if (EdsStatus != EDSLIB_SUCCESS)
            {
                OS_printf("EdsLib_DataTypeDB_UnpackPartialObjectVarSize(): %d\n", (int)EdsStatus);
            }
        }
        else if (!SBN_AppData.BlockPassthrough)
        {
            /* In passthrough mode - copy the payload verbatim */
            memcpy(&SbBufPtr->RawData[ProcessedSize.Bytes], PayloadPtr, PayloadSize);

            MsgEdsId             = HdrEdsId;
            ProcessedSize.Bytes += PayloadSize;
            ProcessedSize.Bits  += EdsLib_OCTETS_TO_BITS(PayloadSize);

            EdsStatus = EDSLIB_SUCCESS;
        }

        if (EdsStatus == EDSLIB_SUCCESS)
        {
            /* Verify that the checksum and basic fields are correct */
            EdsStatus = EdsLib_DataTypeDB_VerifyUnpackedObjectVarSize(EDS_DB,
                                                                      MsgEdsId,
                                                                      SbBufPtr->RawData,
                                                                      MsgStart,
                                                                      EDSLIB_DATATYPEDB_RECOMPUTE_LENGTH,
                                                                      &ProcessedSize);
            if (EdsStatus != EDSLIB_SUCCESS)
            {
                OS_printf("EdsLib_DataTypeDB_VerifyUnpackedObject(): %d\n", (int)EdsStatus);
            }
        }
    }

    /* Note that it is impossible to have a "bare header" message - there always
     * must be some payload (which can be a secondary header) */
    if (EdsStatus == EDSLIB_SUCCESS && ProcessedSize.Bits > HdrInfo.Size.Bits)
    {
        /* The diff is the actual size of the payload that was unpacked */
        UnpackSz = EdsLib_BITS_TO_OCTETS(ProcessedSize.Bits - HdrInfo.Size.Bits);
    }
    else
    {
        /* If something went wrong, we need to release the buffer - do not leak it */
        UnpackSz = 0;
        if (SbBufPtr != NULL)
        {
            CFE_SB_ReleaseMessageBuffer(SbBufPtr);
            SbBufPtr = NULL;
        }
    }

    *OutBufPtr = SbBufPtr;

    return UnpackSz;
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_UnpackVersionPayload(SBN_AppMsg_Version_Payload_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    EdsLib_Id_t EdsId;

    EdsId = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_Version_Payload_DATADICTIONARY);

    return SBN_Codec_EdsUnpackObject(EdsId, OutBuf, sizeof(*OutBuf), InputMsg, InputSize);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_PackVersionPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_Version_Payload_t *InputMsg)
{
    EdsLib_Id_t EdsId;

    EdsId = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_Version_Payload_DATADICTIONARY);

    return SBN_Codec_EdsPackObject(EdsId, OutMsg, OutSize, InputMsg, sizeof(*InputMsg));
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_PackPeerSubPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_PeerSub_Payload_t *InputMsg)
{
    size_t       OutputLeft;
    uint8       *OutputPtr;
    EdsLib_Id_t  EdsId;
    size_t       PackSz;
    SBN_SubCnt_t SubIdx;

    SubIdx = 0;

    OutputPtr  = OutMsg;
    OutputLeft = OutSize;

    EdsId  = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_PeerSub_Info_DATADICTIONARY);
    PackSz = SBN_Codec_EdsPackObject(EdsId, OutputPtr, OutputLeft, &InputMsg->Info, sizeof(InputMsg->Info));

    if (PackSz != 0)
    {
        EdsId = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_PeerSub_Entry_DATADICTIONARY);

        OutputPtr  += PackSz;
        OutputLeft -= PackSz;

        while (OutputLeft > 0 && SubIdx < InputMsg->Info.SubCnt)
        {
            PackSz = SBN_Codec_EdsUnpackObject(EdsId,
                                               OutputPtr,
                                               OutputLeft,
                                               &InputMsg->SubList[SubIdx],
                                               sizeof(SBN_AppMsg_PeerSub_Entry_t));
            if (PackSz == 0)
            {
                break;
            }

            OutputPtr  += PackSz;
            OutputLeft -= PackSz;

            ++SubIdx;
        }
    }

    return (OutSize - OutputLeft);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_UnpackPeerSubPayload(SBN_AppMsg_PeerSub_Payload_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    size_t       InputLeft;
    const uint8 *InputPtr;
    EdsLib_Id_t  EdsId;
    size_t       UnpackSz;
    SBN_SubCnt_t SubIdx;

    SubIdx = 0;

    InputPtr  = InputMsg;
    InputLeft = InputSize;

    EdsId    = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_PeerSub_Info_DATADICTIONARY);
    UnpackSz = SBN_Codec_EdsUnpackObject(EdsId, &OutBuf->Info, sizeof(OutBuf->Info), InputPtr, InputLeft);

    if (OutBuf->Info.SubCnt > SBN_MISSION_MAX_SUBS_PER_PEER)
    {
        OutBuf->Info.SubCnt = SBN_MISSION_MAX_SUBS_PER_PEER;
    }

    if (UnpackSz != 0)
    {
        InputPtr  += UnpackSz;
        InputLeft -= UnpackSz;

        EdsId = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_PeerSub_Entry_DATADICTIONARY);

        while (InputLeft > 0 && SubIdx < OutBuf->Info.SubCnt)
        {
            UnpackSz = SBN_Codec_EdsUnpackObject(EdsId,
                                                 &OutBuf->SubList[SubIdx],
                                                 sizeof(SBN_AppMsg_PeerSub_Entry_t),
                                                 InputPtr,
                                                 InputLeft);
            if (UnpackSz == 0)
            {
                break;
            }

            InputPtr  += UnpackSz;
            InputLeft -= UnpackSz;

            ++SubIdx;
        }
    }

    return (InputSize - InputLeft);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_UnpackAppMsgMetaData(SBN_AppMsg_MetaData_t *OutBuf, size_t InputSize, const void *InputMsg)
{
    EdsLib_Id_t EdsId;

    EdsId = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_MetaData_DATADICTIONARY);

    return SBN_Codec_EdsUnpackObject(EdsId, OutBuf, sizeof(*OutBuf), InputMsg, InputSize);
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_PackAppMsgMetaData(void *OutMsg, size_t OutSize, const SBN_AppMsg_MetaData_t *InBuf)
{
    EdsLib_Id_t EdsId;

    EdsId = EDSLIB_MAKE_ID(EDS_INDEX(SBN), EdsContainer_SBN_AppMsg_MetaData_DATADICTIONARY);

    return SBN_Codec_EdsPackObject(EdsId, OutMsg, OutSize, InBuf, sizeof(*InBuf));
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_PackSbMsgHeader(void *OutMsg, size_t OutSize, const CFE_MSG_Message_t *InputMsg)
{
    EdsLib_Id_t EdsId;

    EdsId = EDSLIB_MAKE_ID(EDS_INDEX(CFE_HDR), EdsContainer_CFE_HDR_Message_DATADICTIONARY);
    ;

    return SBN_Codec_EdsPackObject(EdsId, OutMsg, OutSize, InputMsg, sizeof(*InputMsg));
}

/*----------------------------------------------------------------
 *
 * Application-scope internal function
 * See description in declaration for argument/return detail
 *
 *-----------------------------------------------------------------*/
size_t SBN_Codec_PackSbMsgPayload(void                    *PayloadPtr,
                                  size_t                   PayloadSize,
                                  const CFE_MSG_Message_t *MsgHdr,
                                  const CFE_SB_Buffer_t   *BufPtr)
{
    EdsLib_Id_t                    HdrEdsId;
    EdsLib_DataTypeDB_TypeInfo_t   HdrInfo;
    EdsLib_Id_t                    MsgEdsId;
    CFE_MSG_Size_t                 MsgSize;
    EdsLib_SizeInfo_t              MsgMaxSize;
    int32                          EdsStatus;
    EdsLib_SizeInfo_t              ProcessedSize;
    uint8                         *MsgStart;
    size_t                         PackSz;
    const EdsLib_DatabaseObject_t *EDS_DB = CFE_Config_GetObjPointer(CFE_CONFIGID_MISSION_EDS_DB);

    memset(&MsgMaxSize, 0, sizeof(MsgMaxSize));
    EdsStatus = EDSLIB_FAILURE; /* placeholder */

    /* We always have a definition for the header, even in pass through */
    /* The important thing here is to get the size in bits */
    HdrEdsId = EDSLIB_MAKE_ID(EDS_INDEX(CFE_HDR), EdsContainer_CFE_HDR_Message_DATADICTIONARY);
    EdsLib_DataTypeDB_GetTypeInfo(EDS_DB, HdrEdsId, &HdrInfo);

    /* Assume the header has already been encoded */
    ProcessedSize = HdrInfo.Size;

    MsgSize = 0;
    CFE_MSG_GetSize(MsgHdr, &MsgSize);
    if (MsgSize > HdrInfo.Size.Bytes)
    {
        /* Check if an EDS definition exists.  This always sets the output. */
        /* This is done on the _original_ message as that is where we would find the MsgId which
         * maps to our own CMD/TLM database. (The one in the modified header would refer to the
         * msgid on the peer, not ours) */
        SBN_Codec_EdsLookupMsgId(&BufPtr->Msg, &MsgEdsId, &MsgMaxSize);
        if (!EdsLib_Is_Valid(MsgEdsId) && !SBN_AppData.BlockPassthrough)
        {
            /* NOTE: this adjusts for the difference between encoded and decoded header sizes. */
            MsgMaxSize.Bits  = HdrInfo.Size.Bits + EdsLib_OCTETS_TO_BITS(PayloadSize);
            MsgMaxSize.Bytes = HdrInfo.Size.Bytes + PayloadSize;
        }
    }

    /* Always prune the Bytes to the actual/real size of the input message */
    if (MsgMaxSize.Bytes > MsgSize)
    {
        MsgMaxSize.Bytes = MsgSize;
    }

    if (MsgSize <= MsgMaxSize.Bytes)
    {
        /* If we were able to identify an EDS-defined type, use it for encode */
        if (EdsLib_Is_Valid(MsgEdsId))
        {
            /* The pointer passed in refers to the payload (after the header) but the EDS
             * encoding library needs to look at the header - so we locate the pointer to
             * the original header data.  Note that EdsLib will not re-encode the header,
             * it just looks at the decoded data.  The pointers just have to be consistent,
             * i.e. the native ptr refers to the start of the message, so the packed ptr
             * must also point to the start of the message. */
            MsgStart  = PayloadPtr;
            MsgStart -= EdsLib_BITS_TO_OCTETS(ProcessedSize.Bits);

            /* Use EDS to copy the message payload content */
            EdsStatus = EdsLib_DataTypeDB_PackPartialObjectVarSize(EDS_DB,
                                                                   &MsgEdsId,
                                                                   MsgStart,
                                                                   BufPtr->RawData,
                                                                   &MsgMaxSize,
                                                                   &ProcessedSize);
            if (EdsStatus != EDSLIB_SUCCESS)
            {
                OS_printf("EdsLib_DataTypeDB_PackPartialObjectVarSize(): %d\n", (int)EdsStatus);
            }
        }
        else if (!SBN_AppData.BlockPassthrough)
        {
            /* In passthrough mode - copy the payload verbatim */
            memcpy(PayloadPtr, &BufPtr->RawData[ProcessedSize.Bytes], PayloadSize);

            MsgEdsId             = HdrEdsId;
            ProcessedSize.Bytes += PayloadSize;
            ProcessedSize.Bits  += EdsLib_OCTETS_TO_BITS(PayloadSize);

            EdsStatus = EDSLIB_SUCCESS;
        }

        if (EdsStatus == EDSLIB_SUCCESS)
        {
            EdsStatus = EdsLib_DataTypeDB_FinalizePackedObjectVarSize(EDS_DB,
                                                                      MsgEdsId,
                                                                      BufPtr->RawData,
                                                                      MsgStart,
                                                                      &ProcessedSize);
            if (EdsStatus != EDSLIB_SUCCESS)
            {
                OS_printf("EdsLib_DataTypeDB_FinalizePackedObjectVarSize(): %d\n", (int)EdsStatus);
            }
        }
    }

    if (EdsStatus == EDSLIB_SUCCESS && ProcessedSize.Bits > HdrInfo.Size.Bits)
    {
        /* The diff is the actual size of the payload that was unpacked */
        PackSz = EdsLib_BITS_TO_OCTETS(ProcessedSize.Bits - HdrInfo.Size.Bits);
    }
    else
    {
        PackSz = 0;
    }

    return PackSz;
}
