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
#define SBN_FILTER_VERSION   2 /* SBN_Init() returns SBN_Status_t */

#endif /*_sbn_version_*/
