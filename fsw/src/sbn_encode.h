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

#ifndef SBN_ENCODE_H
#define SBN_ENCODE_H

#include "sbn_msg.h"
#include "cfe_sb_api_typedefs.h"
#include "cfe_msg_hdr.h"
#include "sbn_msg.h"

/*************************************************************** */
/**
 * @brief Gets a buffer for building a telemetry message
 *
 * This returns a block of memory suitable for temporarily storing
 * TLM message data as the message is constructed.  It may be a temporary
 * buffer or it may directly be a SB buffer, depending on the underlying
 * encoder.
 *
 * @note The caller must only use one buffer at a time, ensuring
 * that the buffer is released (either directly or by sending it on).
 * This function may return the same buffer for every call.
 *
 * @param   MsgSize  The size of the message to be stored
 * @returns Pointer to temporary buffer
 * @retval  NULL if no buffer is available
 */
SBN_TlmBase_t *SBN_Codec_GetTlmBuffer(size_t MsgSize);

/*************************************************************** */
/**
 * @brief Releases a TLM buffer without packing or sending it
 *
 * This releases a block previously obtained from SBN_Codec_GetTlmBuffer()
 * without sending the message.  It effectively drops the message.
 *
 * Callers must ensure that every call to SBN_Codec_GetTlmBuffer() is
 * followed by either SBN_Codec_ReleaseTlmBuffer() or SBN_Codec_PackTlm()
 *
 * @param   MsgPtr  Pointer from a previous call to SBN_Codec_GetTlmBuffer()
 */
void SBN_Codec_ReleaseTlmBuffer(SBN_TlmBase_t *MsgPtr);

/*************************************************************** */
/**
 * @brief Packs a TLM  buffer in order to send it to the software bus
 *
 * This prepares the temporary buffer previously obtained via
 * SBN_Codec_GetTlmBuffer() for sending to the software bus.  Data
 * in the temporary buffer is packed in a suitable form for forwarding.
 *
 * @note This also consumes/releases the temporary buffer.  The caller must
 * NOT access the temporary buffer in any way after a successful invocation
 * of this function.
 *
 * If this returns NULL due to an error, then the input buffer will not be
 * consumed/released.  The caller should still free the buffer after reporting
 * the error and/or taking any corrective action.
 *
 * @param   MsgPtr  Pointer from a previous call to SBN_Codec_GetTlmBuffer()
 * @returns Pointer to software bus buffer, populated with the packed data
 * @retval  NULL    if the software bus memory pool is empty
 */
CFE_SB_Buffer_t *SBN_Codec_PackTlm(const SBN_TlmBase_t *MsgPtr);

/*************************************************************** */
/**
 * @brief Unpacks the message metadata from a received network message
 *
 * Populates the supplied buffer with the decoded data found in the
 * received message.
 *
 * @param[out] OutBuf    Pointer to a buffer to hold the decoded data, will be filled
 * @param[in]  InputSize Size of input/encoded data
 * @param[in]  InputMsg  Pointer to input/encoded data
 * @returns Number of bytes processed from input/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_UnpackAppMsgMetaData(SBN_AppMsg_MetaData_t *OutBuf, size_t InputSize, const void *InputMsg);

/*************************************************************** */
/**
 * @brief Unpacks the version payload from a received network message
 *
 * Populates the supplied buffer with the decoded data found in the
 * received message.
 *
 * @param[out] OutBuf    Pointer to a buffer to hold the decoded data, will be filled
 * @param[in]  InputSize Size of input/encoded data
 * @param[in]  InputMsg  Pointer to input/encoded data
 * @returns Number of bytes processed from input/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_UnpackVersionPayload(SBN_AppMsg_Version_Payload_t *OutBuf, size_t InputSize, const void *InputMsg);

/*************************************************************** */
/**
 * @brief Unpacks the subscription payload from a received network message
 *
 * Populates the supplied buffer with the decoded data found in the
 * received message.
 *
 * @param[out] OutBuf    Pointer to a buffer to hold the decoded data, will be filled
 * @param[in]  InputSize Size of input/encoded data
 * @param[in]  InputMsg  Pointer to input/encoded data
 * @returns Number of bytes processed from input/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_UnpackPeerSubPayload(SBN_AppMsg_PeerSub_Payload_t *OutBuf, size_t InputSize, const void *InputMsg);

/*************************************************************** */
/**
 * @brief Unpacks the software bus message header from a received network message
 *
 * Populates the supplied buffer with the decoded data found in the
 * received message.
 *
 * @param[out] OutBuf    Pointer to a buffer to hold the decoded data, will be filled
 * @param[in]  InputSize Size of input/encoded data
 * @param[in]  InputMsg  Pointer to input/encoded data
 * @returns Number of bytes processed from input/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_UnpackSbMsgHeader(CFE_MSG_Message_t *OutBuf, size_t InputSize, const void *InputMsg);

/*************************************************************** */
/**
 * @brief Unpacks the software bus message payload from a received network message
 *
 * Populates the supplied buffer with the decoded data found in the received message,
 * resulting in a complete message ready to send to the software bus.  The data is output
 * in the form of a complete SB message buffer, which is obtained dynamically from software
 * bus depending on the size of the actual message being sent.
 *
 * Note that decoding may need to reference the actual/pending msg header to determine
 * the payload format.  This may be different than the original header as it was received
 * from the network if MsgID translations/filtering is being performed.
 *
 * The final message will be comprised of the passed-in header combined with the decoded
 * payload from the original message.
 *
 * @note This may be a verbatim/pass-through if SBN is not aware of the payload format
 *
 * Also note that the "Payload" in this context is anything beyond the primary header,
 * which includes the secondary header and any additional data.  In cFS this is always nonzero
 * in size, since all messages must at least have a secondary header.  CCSDS does not allow
 * an encoding of a bare spacepacket with no data.  Because of this, a valid decode will always
 * return a nonzero size, even for simple command messages that have no SB payload.
 *
 * @param[out] OutBufPtr Will be set to the resulting SB buffer
 * @param[in]  MsgHdr    Message header (after any filtering/modifications have been applied)
 * @param[in]  PayloadSize Size of input/encoded data
 * @param[in]  PayloadPtr  Pointer to input/encoded data
 * @returns Number of bytes processed from input/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_UnpackSbMsgPayload(CFE_SB_Buffer_t        **OutBufPtr,
                                    const CFE_MSG_Message_t *MsgHdr,
                                    size_t                   PayloadSize,
                                    const void              *PayloadPtr);

/*************************************************************** */
/**
 * @brief Packs the message metadata for sending in a network message
 *
 * Fills the output buffer with encoded data representing the message metadata
 *
 * @param[out] OutMsg    Pointer to hold output/encoded data
 * @param[in]  OutSize   Maximum Size of output/encoded data
 * @param[in]  InBuf     Pointer to native/decoded buffer
 * @returns Number of bytes processed into output/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_PackAppMsgMetaData(void *OutMsg, size_t OutSize, const SBN_AppMsg_MetaData_t *InBuf);

/*************************************************************** */
/**
 * @brief Packs the protocol version payload for sending in a network message
 *
 * Fills the output buffer with encoded data representing the version payload
 *
 * @param[out] OutMsg    Pointer to hold output/encoded data
 * @param[in]  OutSize   Maximum Size of output/encoded data
 * @param[in]  InputMsg  Pointer to native/decoded buffer
 * @returns Number of bytes processed into output/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_PackVersionPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_Version_Payload_t *InputMsg);

/*************************************************************** */
/**
 * @brief Packs the subscription payload for sending in a network message
 *
 * Fills the output buffer with encoded data representing the subscription data
 *
 * @param[out] OutMsg    Pointer to hold output/encoded data
 * @param[in]  OutSize   Maximum Size of output/encoded data
 * @param[in]  InputMsg  Pointer to native/decoded buffer
 * @returns Number of bytes processed into output/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_PackPeerSubPayload(void *OutMsg, size_t OutSize, const SBN_AppMsg_PeerSub_Payload_t *InputMsg);

/*************************************************************** */
/**
 * @brief Packs a software bus message header for sending in a network message
 *
 * Fills the output buffer with encoded data representing the header data
 *
 * @param[out] OutMsg    Pointer to hold output/encoded data
 * @param[in]  OutSize   Maximum Size of output/encoded data
 * @param[in]  InputMsg  Pointer to native/decoded buffer
 * @returns Number of bytes processed into output/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_PackSbMsgHeader(void *OutMsg, size_t OutSize, const CFE_MSG_Message_t *InputMsg);

/*************************************************************** */
/**
 * @brief Packs a software bus message payload for sending in a network message
 *
 * Fills the output buffer with encoded data representing the message payload
 *
 * Two different versions of the Message header are passed in.  This is because the
 * filtering may have modified the header, but encoding may need to reference the
 * original (unmodified) header to determine the payload format.  These may be
 * identical if there are no filters which change the message header.
 *
 * @note This may be a verbatim/pass-through if SBN is not aware of the payload format
 *
 * Also note that the "Payload" in this context is anything beyond the primary header,
 * which includes the secondary header and any additional data.  In cFS this is always nonzero
 * in size, since all messages must at least have a secondary header.  CCSDS does not allow
 * an encoding of a bare spacepacket with no data.  Because of this, a valid decode will always
 * return a nonzero size, even for simple command messages that have no SB payload.
 *
 * @param[out] PayloadPtr    Pointer to hold output/encoded data
 * @param[in]  PayloadSize   Maximum Size of output/encoded data
 * @param[in]  MsgHdr        Pointer to native/decoded message header (may have been modified by a filter)
 * @param[in]  BufPtr        Pointer to native/decoded complete message (original unmodified from SB)
 * @returns Number of bytes processed into output/encoded data
 * @retval  0 if failure
 */
size_t SBN_Codec_PackSbMsgPayload(void                    *PayloadPtr,
                                  size_t                   PayloadSize,
                                  const CFE_MSG_Message_t *MsgHdr,
                                  const CFE_SB_Buffer_t   *BufPtr);

#endif
