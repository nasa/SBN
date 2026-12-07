-- LUA code for a Wireshark protocol dissector for SBN messages.
-- TODO: would be nice to auto-decode CCSDS payloads in "app" messages.
--
-- For install instructions, see:
--         https://www.wireshark.org/docs/wsdg_html_chunked/wsluarm.html

-- change below or use "Decode As..." to decode SBN messages.

local sbn_port_udp1 = 3234
local sbn_port_udp2 = 3235

local proto_sbn = Proto("cfs_sbn", "Core Flight Software - Software Bus Networking")

local proto_sbn_types = {
    [0] = "NOMSG",
    [1] = "SUB",
    [2] = "UNSUB",
    [3] = "APP",
    [4] = "PROTO",
    [160] = "UDP_HEARTBEAT",
    [161] = "UDP_ANNOUNCE",
    [162] = "UDP_DISCONNECT"
}

local proto_sbn_msgsz = ProtoField.uint32("cfs_sbn.MsgSz", "MsgSz", base.DEC)

local proto_sbn_type =
    ProtoField.uint8("cfs_sbn.MsgType", "MsgType", base.DEC, proto_sbn_types)

local proto_sbn_cpuid = ProtoField.uint32("cfs_sbn.CPUID", "CPUID", base.DEC)
local proto_sbn_scid = ProtoField.uint32("cfs_sbn.SCID", "CPUID", base.DEC)

local proto_sbn_pver =
    ProtoField.uint8("cfs_sbn.Proto.Ver", "Protocol Version", base.DEC)

local proto_sbn_ident =
    ProtoField.string("cfs_sbn.sub.Ident", "Ident", base.ASCII)

local proto_sbn_sub_cnt =
    ProtoField.uint16("cfs_sbn.sub.Cnt", "Sub Count", base.DEC)

local proto_sbn_sub_mid =
    ProtoField.uint32("cfs_sbn.sub.MID", "Sub MID", base.HEX)
local proto_sbn_sub_qos =
    ProtoField.uint16("cfs_sbn.sub.QOS", "Sub QOS", base.DEC)

proto_sbn.fields = {
    proto_sbn_msgsz,
    proto_sbn_type,
    proto_sbn_cpuid,
    proto_sbn_scid,
    proto_sbn_pver,
    proto_sbn_ident,
    proto_sbn_sub_cnt,
    proto_sbn_sub_mid,
    proto_sbn_sub_qos
}

local proto_sb = Proto("cfs_sb", "Core Flight Software - Software Bus")

local proto_cfssb_msgver =
    ProtoField.uint8("cfs_sb.MsgVer", "CCSDS Version", base.DEC, nil, 0xE0)
local proto_cfssb_cmdflag =
    ProtoField.bool("cfs_sb.CmdFlag", "CCSDS Command Flag", base.HEX, nil, 0x10)
local proto_cfssb_secflag =
    ProtoField.bool("cfs_sb.SecHdrFlag", "CCSDS Secondary Header Flag", base.HEX, nil, 0x08)
local proto_cfssb_apid =
    ProtoField.uint16("cfs_sb.ApId", "CCSDS Application ID", base.HEX, nil, 0x7FF)
local proto_cfssb_msgid =
    ProtoField.uint16("cfs_sb.MsgId", "Message ID", base.HEX)
local proto_cfssb_seqflag =
    ProtoField.uint8("cfs_sb.SeqFlag", "Sequence Flags", base.HEX, nil, 0xC0)
local proto_cfssb_seqnum =
    ProtoField.uint16("cfs_sb.SeqNum", "Sequence Number", base.DEC, nil, 0x3FFF)
local proto_cfssb_len =
    ProtoField.uint16("cfs_sb.Len", "Length", base.DEC)
local proto_cfssb_cmdfc =
    ProtoField.uint8("cfs_sb.cmd.fc", "Command Function Code", base.DEC)
local proto_cfssb_cmdcsum =
    ProtoField.uint8("cfs_sb.cmd.csum", "Command Checksum", base.HEX)
local proto_cfssb_tlmsec =
    ProtoField.uint32("cfs_sb.tlm.sec", "Telemetry Seconds", base.DEC)
local proto_cfssb_tlmsubsec =
    ProtoField.uint16("cfs_sb.tlm.subsec", "Telemetry Subseconds", base.HEX)

proto_sb.fields = {
  proto_cfssb_msgver,
  proto_cfssb_cmdflag,
  proto_cfssb_secflag,
  proto_cfssb_apid,
  proto_cfssb_msgid,
  proto_cfssb_seqflag,
  proto_cfssb_seqnum,
  proto_cfssb_len,
  proto_cfssb_cmdfc,
  proto_cfssb_cmdcsum,
  proto_cfssb_tlmsec,
  proto_cfssb_tlmsubsec
}

function proto_sb.dissector(buffer, pinfo, tree)
    if buffer:len() < 6 then return end
    pinfo.cols.protocol = proto_sb.name

    local subtree = tree:add(proto_sb, buffer(), "SB Data")
    local offset = 0

    local flag1_byte = buffer(offset, 1)
    subtree:add(proto_cfssb_msgver, flag1_byte)
    subtree:add(proto_cfssb_cmdflag, flag1_byte)
    local is_cmd = flag1_byte:bitfield(3,1)
    subtree:add(proto_cfssb_secflag, flag1_byte)
    local has_sec = flag1_byte:bitfield(4,1)
    subtree:add(proto_cfssb_apid, buffer(offset, 2))
    offset = offset + 2

    subtree:add(proto_cfssb_seqflag, buffer(offset, 1))
    subtree:add(proto_cfssb_seqnum, buffer(offset, 2))
    offset = offset + 2

    local len_word = buffer(offset, 2)
    local len = len_word:uint() + 7
    local lenf = subtree:add(proto_cfssb_len, len_word)
    lenf:append_text(string.format(" (%d)", len))
    offset = offset + 2

    if (has_sec) then
        if (is_cmd) then
          subtree:add(proto_cfssb_cmdfc, buffer(offset, 1))
          offset = offset + 1
          subtree:add(proto_cfssb_cmdcsum, buffer(offset, 1))
          offset = offset + 1 
        else
          subtree:add(proto_cfssb_tlmsec, buffer(offset, 4))
          offset = offset + 4
          subtree:add(proto_cfssb_tlmsubsec, buffer(offset, 2))
          offset = offset + 2
        end
    end

    if (len > offset) then
      local payload = Dissector.get("data")
      payload:call(buffer(offset, len - offset):tvb(), pinfo, subtree)
    end
end

function proto_sbn.dissector(buffer, pinfo, tree)
    if buffer:len() == 0 then return end
    pinfo.cols.protocol = proto_sbn.name

    local subtree = tree:add(proto_sbn, buffer(), "SBN Data")
    local offset = 0

    subtree:add(proto_sbn_msgsz, buffer(offset, 4))
    offset = offset + 4

    subtree:add(proto_sbn_type, buffer(offset, 1))
    local msgtype = buffer(offset, 1):uint()
    offset = offset + 1

    subtree:add(proto_sbn_cpuid, buffer(offset, 4))
    offset = offset + 4
    subtree:add(proto_sbn_scid, buffer(offset, 4))
    offset = offset + 4

    if msgtype == 4 then -- proto
        subtree:add(proto_sbn_pver, buffer(offset, 1))
        offset = offset + 1
    end

    if msgtype == 1 or msgtype == 2 then -- sub/unsub
        subtree:add(proto_sbn_ident, buffer(offset, 48))
        offset = offset + 48
        subtree:add(proto_sbn_sub_cnt, buffer(offset, 2))
        local sub_cnt = buffer(offset, 2):uint()
        offset = offset + 2

        for i = 1, sub_cnt, 1 do
            subtree:add(proto_sbn_sub_mid, buffer(offset, 4))
            offset = offset + 4
            subtree:add(proto_sbn_sub_qos, buffer(offset, 2))
            offset = offset + 2
        end
    end

    if msgtype == 3 then
        local ccsds = Dissector.get('cfs_sb') or Dissector.get("ccsds") or Dissector.get("data")
        ccsds:call(buffer(offset):tvb(), pinfo, subtree)
    end
end

DissectorTable.get("udp.port"):add(sbn_port_udp1, proto_sbn)
DissectorTable.get("udp.port"):add(sbn_port_udp2, proto_sbn)
