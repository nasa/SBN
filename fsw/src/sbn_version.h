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

#ifndef _sbn_version_
#define _sbn_version_

/* version updates when there's a change in the API's or other functional changes */
#define SBN_MAJOR_VERSION 7
#define SBN_MINOR_VERSION 0
#define SBN_REVISION      2

/*
 * Changes for protocol intf version 6->7:
 *  The last parameter for Send/Recv ops now has a defined SBN_BufferDest_t* type instead of void*
 *  (this requires a corresponding update in the module to match)
 */
#define SBN_PROTOCOL_VERSION 7

/*
 * Changes for protocol intf version 2->3:
 *  The buffer passed in to the mutation filter is a raw network message, as received from, or about
 *  to be sent to the protocol.  Any modifications to the message must be performed directly on the
 *  encoded data in the message.
 *
 *  For traditional (non-EDS) builds where the CFE_MSG_Message_t header is copied directly to the
 *  network and all payload bytes are passed through as-is, this is transparent and will make a
 *  difference.  However in an EDS build, a native CFE_MSG_Message_t in memory is different than
 *  an encoded header on the network.  If a filter is intended to work in both EDS and non-EDS
 *  builds, then it must _not_ cast the data directly as a CFE_MSG_Message_t, as this is no longer
 *  valid and will result in undefined behavior.
 *
 *  Changes to the interface function definition:
 *   - there is no longer a separate Send/Recv interface call.  The context info is extended to
 *     include the direction of flow.  Notably this allows a RemapMID operation to also be aware
 *     of the direction of flow without needing a separate interface for each direction.
 *   - a size parameter (input+output) is added to the message filter interface.  Upon invocation
 *     this will be set to the real/actual size of the message.  The filter can extend or trim
 *     the message as needed, so long as it fits within the same buffer.
 *
 *  To facilitate the above, the SBN_Filter_Ctx_t struct is extended with more info:
 *   - the size of the buffer storing the message (in case a message is extended, this is the limit)
 *   - the direction of flow (enables a remap filter to better apply mapping rules)
 *
 *  Finally, The context is also passed as const, as this may improve possible optimization in some cases
 */
#define SBN_FILTER_VERSION 3

#endif /*_sbn_version_*/
