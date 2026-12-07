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

#ifndef SBN_INTERFACES_H
#define SBN_INTERFACES_H

#include "cfe.h"
#include "sbn_types.h"
#include "sbn_msg.h"
#include "sbn_platform_cfg.h"
#include "sbn_extern_typedefs.h"
#include "cfe_resourceid.h"

/**
 * \brief  SBN Peer Id to primitive type definition
 */
typedef CFE_RESOURCEID_BASE_TYPE SBN_PeerId_t;

/**
 * \brief  SBN Net Id to primitive type definition
 */
typedef CFE_RESOURCEID_BASE_TYPE SBN_NetId_t;

/**
 * \brief Cast/Convert a generic CFE_ResourceId_t to a SBN_NetId_t
 */
#define SBN_NETID_C(val) ((SBN_NetId_t)CFE_RESOURCEID_WRAP(val))

/**
 * \brief Cast/Convert a generic CFE_ResourceId_t to a SBN_PeerId_t
 */
#define SBN_PEERID_C(val) ((SBN_PeerId_t)CFE_RESOURCEID_WRAP(val))

/**
 * \brief  A SBN_NetId_t value which is always invalid
 *
 * This may be used as a safe initializer for SBN_NetId_t values
 */
#define SBN_NETID_UNDEFINED SBN_NETID_C(CFE_RESOURCEID_UNDEFINED)

/**
 * \brief  A SBN_PeerId_t value which is always invalid
 *
 * This may be used as a safe initializer for SBN_PeerId_t values
 */
#define SBN_PEERID_UNDEFINED SBN_PEERID_C(CFE_RESOURCEID_UNDEFINED)

typedef struct SBN_IfOps_s SBN_IfOps_t;

/**
 * @brief The interface struct for an SBN net
 *
 * This struct contains the details of the SBN net which are shared
 * between SBN itself and the SBN module implementing the communication
 * protocol.  Changes to this struct may affect module compatibility.
 *
 * All net-based protocol implementation calls use this object as the context.
 */
typedef struct SBN_NetInterface_s SBN_NetInterface_t;

/**
 * @brief The interface struct for an SBN peer
 *
 * This struct contains the details of the SBN peer which are shared
 * between SBN itself and the SBN module implementing the communication
 * protocol.  Changes to this struct may affect module compatibility.
 *
 * All peer-based protocol implementation calls use this object as the context.
 */
typedef struct SBN_PeerInterface_s SBN_PeerInterface_t;

/**
 * @brief The internal record for an SBN net
 *
 * This struct contains the full details for the net, and is
 * NOT exposed to any modules.  This is not part of the API between
 * modules and SBN, it is visible to SBN proper only.
 */
typedef struct SBN_NetRecord SBN_NetRecord_t;

/**
 * @brief The internal record for an SBN peer
 *
 * This struct contains the full details for the peer, and is
 * NOT exposed to any modules.  This is not part of the API between
 * modules and SBN, it is visible to SBN proper only.
 */
typedef struct SBN_PeerRecord SBN_PeerRecord_t;

/**
 * @brief Metadata object for SBN messages
 *
 * Summarizes the message details including the type and size,
 * as well as allocation details such as the pointer and size
 * of the storage buffer.
 *
 * This simplifies calling between handling functions as this
 * information can all be passed in a single parameter.
 *
 * This buffer is intended to store raw data from the network,
 * in the encoded form.
 */
typedef struct SBN_NetBufferDesc
{
    size_t TailPos;
    size_t MaxSz;
    uint8 *BasePtr;
} SBN_NetBufferDesc_t;

/**
 * Gets the pointer to a specific buffer position
 *
 * @note this does not do error checking, it is the responsibility of the caller to ensure that the position is valid
 *
 * @param[in] NetBuf   The buffer object
 * @param[in] Position The buffer position
 * @returns Pointer to the given position
 */
static inline void *SBN_NetBuffer_GetPtr(SBN_NetBufferDesc_t *NetBuf, size_t Position)
{
    return (NetBuf->BasePtr + Position);
}

/**
 * Gets the pointer to the buffer tail position
 *
 * @param[in] NetBuf   The buffer object
 * @returns Pointer to the tail position
 */
static inline void *SBN_NetBuffer_GetTail(SBN_NetBufferDesc_t *NetBuf)
{
    return SBN_NetBuffer_GetPtr(NetBuf, NetBuf->TailPos);
}

/**
 * Gets the amount of bytes remaining in the buffer
 *
 * @param[in] NetBuf   The buffer object
 * @returns Number of bytes remaining
 */
static inline size_t SBN_NetBuffer_GetAvail(SBN_NetBufferDesc_t *NetBuf)
{
    return (NetBuf->MaxSz - NetBuf->TailPos);
}

/**
 * Gets the current tail position of the buffer
 *
 * @param[in] NetBuf   The buffer object
 * @returns Tail position in bytes
 */
static inline size_t SBN_NetBuffer_GetPosition(SBN_NetBufferDesc_t *NetBuf)
{
    return NetBuf->TailPos;
}

/**
 * Advances the tail pointer by the given amount
 *
 * @note this does not do error checking, it is the responsibility of the caller to ensure that the advance amount is
 * valid
 *
 * @param[in] NetBuf   The buffer object
 * @param[in] Amount   The amount to advance the tail position
 */
static inline void SBN_NetBuffer_Advance(SBN_NetBufferDesc_t *NetBuf, size_t Amount)
{
    NetBuf->TailPos += Amount;
}

/**
 * A union of the various types of protocol messages
 *
 * This creates a buffer capable of holding the decoded data associated
 * with any SBN protocol message payload.
 */
typedef union SBN_ProtocolMsg_Payload
{
    SBN_AppMsg_Version_Payload_t Version;
    SBN_AppMsg_PeerSub_Payload_t PeerSub;
    CFE_MSG_Message_t            AppMsg;
} SBN_ProtocolMsg_Payload_t;

/**
 * @brief Metadata object for SBN messages
 *
 * Summarizes the message details including the type and size,
 * as well as allocation details such as the pointer and size
 * of the storage buffer.
 *
 * This simplifies calling between handling functions as this
 * information can all be passed in a single parameter.
 *
 * This buffer stores both raw data from the network as well
 * as decoded data for runtime use.
 */
typedef struct SBN_BufferDesc
{
    SBN_NetBufferDesc_t       NetBuf;   /**< The message data in encoded/network form */
    SBN_ProtocolMsg_Payload_t ProtoMsg; /**< The intermediate message data in decoded/native form */
} SBN_BufferDesc_t;

/**
 * SBN packs messages for transmission over the wire, reducing the size to the minimum
 * required (structs in memory are padded to align values and pointers to CPU-friendly
 * alignments.)
 *
 * @note The packed size is likely smaller than an in-memory's struct
 * size, as the compiler will align objects.
 * SBN headers are MsgSz + MsgType + ProcessorID
 * SBN subscription messages are MsgID + QoS
 *
 * Note that the MsgType is an enum (int) internally but is packed as a uint8
 */
#define SBN_PACKED_HDR_SZ (sizeof(SBN_MsgSz_t) + sizeof(uint8) + sizeof(SBN_ProcessorID_t) + sizeof(SBN_SpacecraftID_t))
#define SBN_PACKED_SUB_SZ                                             \
    (SBN_PACKED_HDR_SZ + SBN_MISSION_IDENT_LEN + sizeof(SBN_SubCnt_t) \
     + (sizeof(CFE_SB_MsgId_t) + sizeof(CFE_SB_Qos_t)) * SBN_MISSION_MAX_SUBS_PER_PEER)
#define SBN_MAX_PACKED_MSG_SZ (SBN_PACKED_HDR_SZ + CFE_MISSION_SB_MAX_SB_MSG_SIZE)

/**
 * Filters modify messages in place, doing such things as byte swapping, packing/unpacking, etc.
 *
 * @return SBN_SUCCESS if processing nominal, SBN_IF_EMPTY if the message should not be transmitted, SBN_ERROR for
 * other error conditions.
 */
typedef struct
{
    SBN_ProcessorID_t  MyProcessorID;
    SBN_SpacecraftID_t MySpacecraftID;

    SBN_ProcessorID_t  PeerProcessorID;
    SBN_SpacecraftID_t PeerSpacecraftID;
} SBN_Filter_Ctx_t;

/**
 * Basic counters for SBN Peers
 *
 * This is put into a sub-structure so it can be more easily
 * passed around and (possibly) cleared or snapshotted when needed.
 */
typedef struct SBN_IntfCounts
{
    SBN_HkCounter_t SendCnt;
    SBN_HkCounter_t RecvCnt;
    SBN_HkCounter_t SendErrCnt;
    SBN_HkCounter_t RecvErrCnt;
} SBN_IntfCounts_t;

/**
 * Basic counters for SBN Peers
 *
 * This is put into a sub-structure so it can be more easily
 * passed around and (possibly) cleared or snapshotted when needed.
 */
typedef struct SBN_SubscriptionSet
{
    SBN_Subs_t   Subs[SBN_MISSION_MAX_SUBS_PER_PEER];
    SBN_SubCnt_t SubCnt;
} SBN_SubscriptionSet_t;

typedef struct
{
    /**
     * Initializes the filter module.
     *
     * @param[in] FilterVersion The version # of the filter API.
     * @param[in] BaseEID The start of the Event ID's for this module.
     *
     * @return CFE_SUCCESS on successful initialization, otherwise error specific to failure.
     */
    SBN_Status_t (*InitModule)(int FilterVersion, SBN_EventID_t BaseEID);

    /**
     * Interface is called to apply a filter algorithm on an SB (CCSDS) message
     * header and body.
     *
     * This API permits modification of the message.
     *
     * @note The MsgBuf parameter is actually of the CFE_MSG_Message_t* pointer
     * type, but is passed as void* for backward compatibility.
     *
     * @param[inout] MsgBuf The message buffer to alter in-place.
     * @param[in] Context The context information for this message (particularly peer info.)
     *
     * @return SBN_SUCCESS when the filter feels it processed the message successfully
     *         (this doesn't necessarily mean the message was altered.)
     *         SBN_IF_EMPTY if the filter believes the message should not be relayed.
     *         SBN_ERROR for all other error conditions.
     */
    SBN_Status_t (*FilterRecv)(void *MsgBuf, SBN_Filter_Ctx_t *Context);

    /**
     * Interface is called to apply a filter algorithm on an SB (CCSDS) message
     * header and body.
     *
     * This API permits modification of the message.
     *
     * @note The MsgBuf parameter is actually of the CFE_MSG_Message_t* pointer
     * type, but is passed as void* for backward compatibility.
     *
     * @param[inout] MsgBuf The message buffer to alter in-place.
     * @param[in] Context The context information for this message (particularly peer info.)
     *
     * @return SBN_SUCCESS when the filter feels it processed the message successfully
     *         (this doesn't necessarily mean the message was altered.)
     *         SBN_IF_EMPTY if the filter believes the message should not be relayed.
     *         SBN_ERROR for all other error conditions.
     */
    SBN_Status_t (*FilterSend)(void *MsgBuf, SBN_Filter_Ctx_t *Context);

    /**
     * Some filter interfaces may alter the message ID of the messages it processes.
     * SBN needs to know this when it relays subscription information to peers.
     *
     * @param[inout] FromToMidPtr A pointer to the message id to be altered, and the resulting
     *        message id when it has been altered.
     * @param[in] Context The context information for this request (particularly peer info.)
     *
     * @return SBN_SUCCESS when the function feels it processed the message remapping successfully
     *         (this doesn't necessarily mean the id was altered.)
     *         SBN_IF_EMPTY if the filter believes the subscription should not be relayed.
     *         SBN_ERROR for all other error conditions.
     */
    SBN_Status_t (*RemapMID)(CFE_SB_MsgId_t *FromToMidPtr, SBN_Filter_Ctx_t *Context);

    /**
     * Interface is called to apply a filter algorithm on an SB (CCSDS) message
     * header, inbound direction.
     *
     * This is a "gatekeeper" API that does not modify the message, but only checks
     * if it should be received or not.  If this check indicates that the message
     * should not be received, then processing can be stopped with no other actions.
     *
     * @param[in] MsgBuf The message buffer to check in-place.
     * @param[in] Context The context information for this message (particularly peer info.)
     *
     * @return SBN_SUCCESS when the filter feels it processed the message successfully
     *         (this doesn't necessarily mean the message was altered.)
     *         SBN_IF_EMPTY if the filter believes the message should not be relayed.
     *         SBN_ERROR for all other error conditions.
     */
    SBN_Status_t (*CheckInbound)(const CFE_MSG_Message_t *Msg, const SBN_Filter_Ctx_t *Context);

    /**
     * Interface is called to apply a filter algorithm on an SB (CCSDS) message
     * header, outbound direction.
     *
     * This is a "gatekeeper" API that does not modify the message, but only checks
     * if it should be forwarded to the peer.  If this check indicates that the message
     * should not be forwarded, then processing can be stopped with no other actions.
     *
     * @param[in] MsgBuf The message buffer to check in-place.
     * @param[in] Context The context information for this message (particularly peer info.)
     *
     * @return SBN_SUCCESS when the filter feels it processed the message successfully
     *         (this doesn't necessarily mean the message was altered.)
     *         SBN_IF_EMPTY if the filter believes the message should not be relayed.
     *         SBN_ERROR for all other error conditions.
     */
    SBN_Status_t (*CheckOutbound)(const CFE_MSG_Message_t *Msg, const SBN_Filter_Ctx_t *Context);

} SBN_FilterInterface_t;

struct SBN_PeerInterface_s
{
    /** @brief The processor ID of this peer (MUST match the ProcessorID.) */
    SBN_ProcessorID_t ProcessorID;

    /** @brief The Spacecraft ID of this peer (MUST match the SpacecraftID.) */
    SBN_SpacecraftID_t SpacecraftID;

    /** @brief A convenience pointer to the net that this peer belongs to. */
    SBN_NetInterface_t *Net;

    SBN_Task_Flag_t TaskFlags;

    /** @brief The pipe ID used to read messages destined for the peer. */
    CFE_SB_PipeId_t Pipe;

    /**
     * @brief A local table of subscriptions the peer has requested.
     * Includes one extra entry for a null termination.
     */
    SBN_SubscriptionSet_t SubSet;

    /**
     * @brief Filters alter message headers/bodies before sending to a peer or after
     *        receiving from the peer.
     */
    const SBN_FilterInterface_t *Filters[SBN_PLATFORM_MAX_FILTERS];
    SBN_ModuleIdx_t              FilterCnt;

    OS_time_t        LastSend, LastRecv;
    SBN_IntfCounts_t Counts;

    bool Connected;

    /** @brief generic blob of bytes for the module-specific data. */
    union
    {
        uint8  _buf[128];
        uint32 _align;
    } ModulePvt[1];
};

struct SBN_NetInterface_s
{
    bool Configured;

    SBN_ModuleIdx_t ProtocolIdx; /* This is only reported in TLM */

    SBN_Task_Flag_t TaskFlags;

    const SBN_IfOps_t *IfOps; /* convenience */

    SBN_PeerIdx_t PeerCnt;

    SBN_PeerId_t PeerIds[SBN_MISSION_MAX_PEER_CNT];

    /**
     * @brief Filters alter message headers/bodies before sending to a peer or after
     *        receiving from the peer.
     */
    const SBN_FilterInterface_t *Filters[SBN_PLATFORM_MAX_FILTERS];
    SBN_ModuleIdx_t              FilterCnt;

    /** @brief generic blob of bytes, module-specific */
    union
    {
        uint8  _buf[128];
        uint32 _align;
    } ModulePvt[1];
};

/**
 * When a protocol module is loaded, SBN provides the module a number of functions for sending,
 * receiving, and processing SBN messages on the local bus.
 */
typedef struct
{
    /**
     * @brief Used by modules to pack messages to send.
     *
     * @param[out] SBNMsgBuf The buffer pointer to receive the packed message.
     *                       Should be MsgSz + SBN_PACKED_HDR_SZ bytes or larger.
     * @param[in] MsgSz The size of the Msg parameter.
     * @param[in] MsgType The type of the Msg (app, sub/unsub, heartbeat, announce).
     * @param[in] ProcessorID The Processor ID of the sender (should be CFE_CPU_ID)
     * @param[in] SpacecraftID The Spacecraft ID of the sender
     * @param[in] Msg The SBN message payload (CCSDS message, sub/unsub)
     *
     * @sa UnpackMsg
     */
    void (*PackMsg)(void              *SBNMsgBuf,
                    SBN_MsgSz_t        MsgSz,
                    SBN_MsgType_t      MsgType,
                    SBN_ProcessorID_t  ProcessorID,
                    SBN_SpacecraftID_t SpacecraftID,
                    void              *Msg);

    /**
     * @brief Used by modules to unpack messages received.
     *
     * @param[in] SBNMsgBuf The buffer pointer containing the SBN message.
     * @param[out] MsgSzPtr The size of the Msg parameter.
     * @param[out] MsgTypePtr The type of the Msg (app, sub/unsub, heartbeat, announce).
     * @param[out] ProcessorIDPtr The Processor ID of the sender (should be CFE_CPU_ID)
     * @param[out] SpacecraftIDPtr The Spacecraft ID of the sender
     * @param[out] Msg The SBN message payload (CCSDS message, sub/unsub, ensure it is at least
     * CFE_MISSION_SB_MAX_SB_MSG_SIZE)
     * @return TRUE if we were unable to unpack/verify the message.
     *
     * @sa PackMsg
     */
    bool (*UnpackMsg)(void               *SBNBuf,
                      SBN_MsgSz_t        *MsgSzPtr,
                      SBN_MsgType_t      *MsgTypePtr,
                      SBN_ProcessorID_t  *ProcessorIDPtr,
                      SBN_SpacecraftID_t *SpacecraftIDPtr,
                      void               *Msg);

    /**
     * Called by backend modules to signal that the connection has been
     * established and that the initial handshake should ensue.
     *
     * @param[in] Peer      The peer to mark as disconnected.
     *
     * @return SBN_SUCCESS on successfully marking the peer connected, otherwise SBN_ERROR.
     */
    SBN_Status_t (*Connected)(SBN_PeerInterface_t *Peer);

    /**
     * Called by backend modules to signal that the connection has been lost.
     *
     * @param[in] Peer      The peer to mark as disconnected.
     *
     * @return SBN_SUCCESS on successfully marking the peer disconnected, otherwise SBN_ERROR.
     */
    SBN_Status_t (*Disconnected)(SBN_PeerInterface_t *Peer);

    /**
     * Used by modules to send protocol-specific messages (which will loop through SBN and come back to the
     * module's send endpoint, particularly UDP which needs to send announcement/heartbeat msgs.)
     *
     * @param[in] MsgType   The type of SBN message to send.
     * @param[in] MsgSz     The size of the message payload.
     * @param[in] Msg       The payload.
     * @param[in] Peer      The peer to send the message to.
     *
     * @return SBN_SUCCESS when message successfully sent, otherwise SBN_ERROR
     */
    SBN_Status_t (*SendNetMsg)(SBN_MsgType_t MsgType, SBN_MsgSz_t MsgSz, void *Msg, SBN_PeerInterface_t *Peer);

    /**
     * @brief For a given network and processor ID, get the peer interface.
     *
     * @param[in] Net The network to check.
     * @param[in] ProcessorID The processor of the peer.
     * @param[in] SpacecraftID The spacecraft of the peer.
     *
     * @return A pointer to the peer interface structure.
     */
    SBN_PeerInterface_t *(*GetPeer)(SBN_NetInterface_t *Net,
                                    SBN_ProcessorID_t   ProcessorID,
                                    SBN_SpacecraftID_t  SpacecraftID);
} SBN_ProtocolOutlet_t;

/**
 * This structure contains function pointers to interface-specific versions
 * of the key SBN functions.  Every interface module must have an equivalent
 * structure that points to the approprate functions for that interface.
 */
struct SBN_IfOps_s
{
    /**
     * Initializes the protocol module.
     *
     * @param[in] FilterVersion The version # of the protocol API.
     * @param[in] BaseEID The start of the Event ID's for this module.
     * @param[in] Outlet The SBN functions provided to protocol modules.
     *
     * @return SBN_SUCCESS on successful initialization, otherwise SBN_ERROR.
     */
    SBN_Status_t (*InitModule)(int ProtocolVersion, SBN_EventID_t BaseEID, SBN_ProtocolOutlet_t *Outlet);

    /**
     * Initializes the host interface.
     *
     * @param[in,out] Net Struct pointer describing a single interface
     * @return SBN_SUCCESS on successful initialization
     *         SBN_ERROR otherwise
     */
    SBN_Status_t (*InitNet)(SBN_NetInterface_t *Host);

    /**
     * Initializes the peer interface.
     *
     * @param[in,out] Peer The peer interface to initialize
     * @return SBN_SUCCESS on successful initialization
     *         SBN_ERROR otherwise
     */
    SBN_Status_t (*InitPeer)(SBN_PeerInterface_t *Peer);

    /**
     * Configures the network interface with the address (a string whose format is defined by
     * the protocol module. For example, UDP uses "hostname:port".
     *
     * @param[in] Net The initialized network interface.
     * @param[in] Address The protocol-specific address.
     *
     * @return SBN_SUCCESS on successful loading.
     */
    SBN_Status_t (*LoadNet)(SBN_NetInterface_t *Net, const char *Address);

    /**
     * Configures the peer interface with the address (a string whose format is defined by
     * the protocol module. For example, TCP uses "hostname:port", serial uses device path.
     *
     * @param[in] Peer The initialized peer interface.
     * @param[in] Address The protocol-specific address.
     *
     * @return SBN_SUCCESS on successful loading.
     */
    SBN_Status_t (*LoadPeer)(SBN_PeerInterface_t *Peer, const char *Address);

    /**
     * SBN will poll any peer that does not have any messages to be sent
     * after a timeout period. This is for (re)establishing connections
     * and handshaking subscriptions.
     *
     * @param[in] Peer The peer to poll.
     *
     * @return SBN_SUCCESS on successful polling, SBN_ERROR otherwise.
     */
    SBN_Status_t (*PollPeer)(SBN_PeerInterface_t *Peer);

    /**
     * Sends a message to a peer over the specified interface.
     * Both protocol and data message buffers are included in the parameters,
     * but only one is used at a time.  The data message buffer is used for
     * un/subscriptions and app messages.  The protocol message buffer is used
     * for announce and heartbeat messages/acks.
     *
     * @param[in] Net Interface data for the network where this peer lives.
     * @param[in] Peer Interface data describing the intended peer recipient.
     * @param[in] MsgType The SBN message type.
     * @param[in] MsgSz The size of the SBN message payload.
     * @param[in] Payload The SBN message payload.
     *
     * @return SBN_SUCCESS when message successfully sent, otherwise SBN_ERROR.
     */
    SBN_Status_t (*Send)(SBN_PeerInterface_t *Peer, SBN_MsgType_t MsgType, SBN_MsgSz_t MsgSz, void *Payload);

    /**
     * Receives an individual message from the specified peer. Note, only
     * define this or the RecvFromNet method, not both!
     *
     * @param[in] Net Interface data for the network where this peer lives.
     * @param[in] Peer Interface data describing the intended peer recipient.
     * @param[out] MsgTypePtr SBN message type received.
     * @param[out] MsgSzPtr Payload size received.
     * @param[out] ProcessorIDPtr ProcessorID of the sender.
     * @param[out] SpacecraftIDPtr SpacecraftID of the sender.
     * @param[out] PayloadBuffer Payload buffer
     *                      (pass in a buffer of CFE_MISSION_SB_MAX_SB_MSG_SIZE)
     *
     * @return SBN_SUCCESS on success, SBN_ERROR on failure
     */
    SBN_Status_t (*RecvFromPeer)(SBN_NetInterface_t  *Net,
                                 SBN_PeerInterface_t *Peer,
                                 SBN_MsgType_t       *MsgTypePtr,
                                 SBN_MsgSz_t         *MsgSzPtr,
                                 SBN_ProcessorID_t   *ProcessorIDPtr,
                                 SBN_SpacecraftID_t  *SpacecraftIDPtr,
                                 void                *PayloadBuffer);

    /**
     * Receives an individual message from the network.
     *
     * @param[in] Net Interface data for the network where this peer lives.
     * @param[out] MsgTypePtr SBN message type received.
     * @param[out] MsgSzPtr Payload size received.
     * @param[out] ProcessorIDPtr ProcessorID of the sender.
     * @param[out] SpacecraftIDPtr SpacecraftID of the sender.
     * @param[out] PayloadBuffer Payload buffer
     *                      (pass in a buffer of CFE_MISSION_SB_MAX_SB_MSG_SIZE)
     *
     * @return SBN_SUCCESS on success, SBN_ERROR on failure
     */
    SBN_Status_t (*RecvFromNet)(SBN_NetInterface_t *Net,
                                SBN_MsgType_t      *MsgTypePtr,
                                SBN_MsgSz_t        *MsgSzPtr,
                                SBN_ProcessorID_t  *ProcessorIDPtr,
                                SBN_SpacecraftID_t *SpacecraftIDPtr,
                                void               *PayloadBuffer);

    /**
     * Unload a network. This will unload all associated peers as well.
     *
     * @param[in] Net Network to unload.
     *
     * @return  SBN_SUCCESS when the net is unloaded.
     *          SBN_ERROR if the net cannot be unloaded.
     *          SBN_NOT_IMPLEMENTED if the module does not implement this
     *          function.
     *
     * @sa LoadNet, LoadPeer, UnloadPeer
     */
    SBN_Status_t (*UnloadNet)(SBN_NetInterface_t *Net);

    /**
     * Unload a peer.
     *
     * @param[in] Peer Peer to unload.
     *
     * @return  SBN_SUCCESS when the peer is unloaded.
     *          SBN_ERROR if the peer cannot be unloaded.
     *          SBN_NOT_IMPLEMENTED if the module does not implement this
     *          function.
     *
     * @sa LoadNet, LoadPeer, UnloadNet
     */
    SBN_Status_t (*UnloadPeer)(SBN_PeerInterface_t *Peer);
};

#endif /* _sbn_interfaces_h_ */
