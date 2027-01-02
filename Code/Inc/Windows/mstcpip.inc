;Include file created by h2inc+ version C.2.3 on (UTC) 01/01/2027 20:46:45
;(C) G. Friedrich April 2024
;Source file: z:\tmp\run\n22\header\10.0.22000.0\shared\mstcpip.h
;             Created on (UTC) 11/09/2021 17:30:52
;             Last modified on (UTC) 11/09/2021 17:30:52

ifndef _MSTCPIP_
  _MSTCPIP_ equ <>
  if (NTDDI_VERSION ge NTDDI_WIN7)
    DEFINE_GUID SOCKET_DEFAULT2_QM_POLICY, 0aec2ef9ch, 3a4dh, 4d3eh, 88h, 42h, 23h, 99h, 42h, 0e3h, 9ah, 47h
    DEFINE_GUID REAL_TIME_NOTIFICATION_CAPABILITY, 6b59819ah, 5caeh, 492dh, 0a9h, 01h, 2ah, 3ch, 2ch, 50h, 16h, 4fh
    DEFINE_GUID REAL_TIME_NOTIFICATION_CAPABILITY_EX, 6843da03h, 154ah, 4616h, 0a5h, 08h, 44h, 37h, 12h, 95h, 0f9h, 6bh
    DEFINE_GUID ASSOCIATE_NAMERES_CONTEXT, 59a38b67h, 0d4feh, 46e1h, 0bah, 3ch, 87h, 0eah, 74h, 0cah, 30h, 49h
  endif
  ifndef GUID_DEFS_ONLY
    include winapifamily.inc
    ;[...]
    ifndef ASSERT
      MSTCPIP_ASSERT_UNDEFINED equ <>
      ifndef ASSERT
      ASSERT macro exp
        exitm <(0)>
      endm
      endif
    endif
    MSTCPIP_INLINE equ <__inline>
    ;[...]
    include nldef.inc
    if (NTDDI_VERSION ge NTDDI_WIN10_RS2)
      TCPSTATE typedef SDWORD
      TCPSTATE_CLOSED equ 0
      TCPSTATE_LISTEN equ 1
      TCPSTATE_SYN_SENT equ 2
      TCPSTATE_SYN_RCVD equ 3
      TCPSTATE_ESTABLISHED equ 4
      TCPSTATE_FIN_WAIT_1 equ 5
      TCPSTATE_FIN_WAIT_2 equ 6
      TCPSTATE_CLOSE_WAIT equ 7
      TCPSTATE_CLOSING equ 8
      TCPSTATE_LAST_ACK equ 9
      TCPSTATE_TIME_WAIT equ 10
      TCPSTATE_MAX equ 11
      _TCPSTATE typedef TCPSTATE

    endif
    ifndef _TRANSPORT_SETTING_COMMON_
      _TRANSPORT_SETTING_COMMON_ equ <>
      TRANSPORT_SETTING_ID struct
        Guid GUID <>
      TRANSPORT_SETTING_ID ends
      PTRANSPORT_SETTING_ID typedef ptr TRANSPORT_SETTING_ID
    endif
    tcp_keepalive struct
      onoff ULONG ?
      keepalivetime ULONG ?
      keepaliveinterval ULONG ?
    tcp_keepalive ends
    CONTROL_CHANNEL_TRIGGER_STATUS typedef SDWORD
    CONTROL_CHANNEL_TRIGGER_STATUS_INVALID equ 0
    CONTROL_CHANNEL_TRIGGER_STATUS_SOFTWARE_SLOT_ALLOCATED equ 1
    CONTROL_CHANNEL_TRIGGER_STATUS_HARDWARE_SLOT_ALLOCATED equ 2
    CONTROL_CHANNEL_TRIGGER_STATUS_POLICY_ERROR equ 3
    CONTROL_CHANNEL_TRIGGER_STATUS_SYSTEM_ERROR equ 4
    CONTROL_CHANNEL_TRIGGER_STATUS_TRANSPORT_DISCONNECTED equ 5
    CONTROL_CHANNEL_TRIGGER_STATUS_SERVICE_UNAVAILABLE equ 6
    PCONTROL_CHANNEL_TRIGGER_STATUS typedef ptr CONTROL_CHANNEL_TRIGGER_STATUS
    CONTROL_CHANNEL_TRIGGER_STATUS_MAX equ <CONTROL_CHANNEL_TRIGGER_STATUS_SYSTEM_ERROR>
    REAL_TIME_NOTIFICATION_SETTING_INPUT struct
      TransportSettingId TRANSPORT_SETTING_ID <>
      BrokerEventGuid GUID <>
    REAL_TIME_NOTIFICATION_SETTING_INPUT ends
    _REAL_TIME_NOTIFICATION_SETTING_INPUT typedef REAL_TIME_NOTIFICATION_SETTING_INPUT
    PREAL_TIME_NOTIFICATION_SETTING_INPUT typedef ptr REAL_TIME_NOTIFICATION_SETTING_INPUT
    REAL_TIME_NOTIFICATION_SETTING_INPUT_EX struct
      TransportSettingId TRANSPORT_SETTING_ID <>
      BrokerEventGuid GUID <>
      Unmark BOOLEAN ?
    REAL_TIME_NOTIFICATION_SETTING_INPUT_EX ends
    _REAL_TIME_NOTIFICATION_SETTING_INPUT_EX typedef REAL_TIME_NOTIFICATION_SETTING_INPUT_EX
    PREAL_TIME_NOTIFICATION_SETTING_INPUT_EX typedef ptr REAL_TIME_NOTIFICATION_SETTING_INPUT_EX
    REAL_TIME_NOTIFICATION_SETTING_OUTPUT struct
      ChannelStatus CONTROL_CHANNEL_TRIGGER_STATUS ?
    REAL_TIME_NOTIFICATION_SETTING_OUTPUT ends
    _REAL_TIME_NOTIFICATION_SETTING_OUTPUT typedef REAL_TIME_NOTIFICATION_SETTING_OUTPUT
    PREAL_TIME_NOTIFICATION_SETTING_OUTPUT typedef ptr REAL_TIME_NOTIFICATION_SETTING_OUTPUT
    ASSOCIATE_NAMERES_CONTEXT_INPUT struct
      TransportSettingId TRANSPORT_SETTING_ID <>
      Handle UINT64 ?
    ASSOCIATE_NAMERES_CONTEXT_INPUT ends
    _ASSOCIATE_NAMERES_CONTEXT_INPUT typedef ASSOCIATE_NAMERES_CONTEXT_INPUT
    PASSOCIATE_NAMERES_CONTEXT_INPUT typedef ptr ASSOCIATE_NAMERES_CONTEXT_INPUT
    SIO_RCVALL equ _WSAIOW(IOC_VENDOR, 1)
    SIO_RCVALL_MCAST equ _WSAIOW(IOC_VENDOR, 2)
    SIO_RCVALL_IGMPMCAST equ _WSAIOW(IOC_VENDOR, 3)
    SIO_KEEPALIVE_VALS equ _WSAIOW(IOC_VENDOR, 4)
    SIO_ABSORB_RTRALERT equ _WSAIOW(IOC_VENDOR, 5)
    SIO_UCAST_IF equ _WSAIOW(IOC_VENDOR, 6)
    SIO_LIMIT_BROADCASTS equ _WSAIOW(IOC_VENDOR, 7)
    SIO_INDEX_BIND equ _WSAIOW(IOC_VENDOR, 8)
    SIO_INDEX_MCASTIF equ _WSAIOW(IOC_VENDOR, 9)
    SIO_INDEX_ADD_MCAST equ _WSAIOW(IOC_VENDOR, 10)
    SIO_INDEX_DEL_MCAST equ _WSAIOW(IOC_VENDOR, 11)
    SIO_RCVALL_MCAST_IF equ _WSAIOW(IOC_VENDOR, 13)
    SIO_RCVALL_IF equ _WSAIOW(IOC_VENDOR, 14)
    SIO_LOOPBACK_FAST_PATH equ _WSAIOW(IOC_VENDOR, 16)
    SIO_TCP_INITIAL_RTO equ _WSAIOW(IOC_VENDOR, 17)
    SIO_APPLY_TRANSPORT_SETTING equ _WSAIOW(IOC_VENDOR, 19)
    SIO_QUERY_TRANSPORT_SETTING equ _WSAIOW(IOC_VENDOR, 20)
    SIO_TCP_SET_ICW equ _WSAIOW(IOC_VENDOR, 22)
    SIO_TCP_SET_ACK_FREQUENCY equ _WSAIOW(IOC_VENDOR, 23)
    if (NTDDI_VERSION ge NTDDI_WIN10_RS3)
      SIO_SET_PRIORITY_HINT equ _WSAIOW(IOC_VENDOR, 24)
    endif
    if (NTDDI_VERSION ge NTDDI_WIN10_FE)
      SIO_PRIORITY_HINT equ <SIO_SET_PRIORITY_HINT>
    endif
    if (NTDDI_VERSION ge NTDDI_WIN10_RS2)
      SIO_TCP_INFO equ _WSAIORW(IOC_VENDOR, 39)
    endif
    if (NTDDI_VERSION ge NTDDI_WIN10_VB)
      SIO_CPU_AFFINITY equ _WSAIOW(IOC_VENDOR, 21)
    endif
    if (NTDDI_VERSION ge NTDDI_WIN10_FE)
      SIO_TIMESTAMPING equ _WSAIOW(IOC_VENDOR, 235)
      TIMESTAMPING_CONFIG struct
        Flags ULONG ?
        TxTimestampsBuffered USHORT ?
      TIMESTAMPING_CONFIG ends
      _TIMESTAMPING_CONFIG typedef TIMESTAMPING_CONFIG
      PTIMESTAMPING_CONFIG typedef ptr TIMESTAMPING_CONFIG
      TIMESTAMPING_FLAG_RX equ 1h
      TIMESTAMPING_FLAG_TX equ 2h
      SO_TIMESTAMP equ 300Ah
      SO_TIMESTAMP_ID equ 300Bh
      SIO_GET_TX_TIMESTAMP equ _WSAIOW(IOC_VENDOR, 234)
      SOCKET_PRIORITY_HINT typedef SDWORD
      SocketPriorityHintVeryLow equ 0
      SocketPriorityHintLow equ 1
      SocketPriorityHintNormal equ 2
      SocketMaximumPriorityHintType equ 3
      PSOCKET_PRIORITY_HINT typedef ptr SOCKET_PRIORITY_HINT
      PRIORITY_STATUS struct
        Sender SOCKET_PRIORITY_HINT ?
        Receiver SOCKET_PRIORITY_HINT ?
      PRIORITY_STATUS ends
      _PRIORITY_STATUS typedef PRIORITY_STATUS
      PPRIORITY_STATUS typedef ptr PRIORITY_STATUS
    endif
    RCVALL_VALUE typedef SDWORD
    RCVALL_OFF equ 0
    RCVALL_ON equ 1
    RCVALL_SOCKETLEVELONLY equ 2
    RCVALL_IPLEVEL equ 3
    PRCVALL_VALUE typedef ptr RCVALL_VALUE
    RCVALL_MAX equ <RCVALL_IPLEVEL>
    RCVALL_IF struct
      Mode RCVALL_VALUE ?
      Interface ULONG ?
    RCVALL_IF ends
    PRCVALL_IF typedef ptr RCVALL_IF
    TCP_INITIAL_RTO_UNSPECIFIED_RTT equ (- 1)
    TCP_INITIAL_RTO_UNSPECIFIED_MAX_SYN_RETRANSMISSIONS equ (- 1)
    TCP_INITIAL_RTO_DEFAULT_RTT equ (0)
    TCP_INITIAL_RTO_DEFAULT_MAX_SYN_RETRANSMISSIONS equ (0)
    TCP_INITIAL_RTO_NO_SYN_RETRANSMISSIONS equ (- 2)
    TCP_INITIAL_RTO_PARAMETERS struct
      Rtt USHORT ?
      MaxSynRetransmissions UCHAR ?
    TCP_INITIAL_RTO_PARAMETERS ends
    _TCP_INITIAL_RTO_PARAMETERS typedef TCP_INITIAL_RTO_PARAMETERS
    PTCP_INITIAL_RTO_PARAMETERS typedef ptr TCP_INITIAL_RTO_PARAMETERS
    TCP_ICW_LEVEL typedef SDWORD
    TCP_ICW_LEVEL_DEFAULT equ 0
    TCP_ICW_LEVEL_HIGH equ 1
    TCP_ICW_LEVEL_VERY_HIGH equ 2
    TCP_ICW_LEVEL_AGGRESSIVE equ 3
    TCP_ICW_LEVEL_EXPERIMENTAL equ 4
    TCP_ICW_LEVEL_COMPAT equ 254
    TCP_ICW_LEVEL_MAX equ 255
    PTCP_ICW_LEVEL typedef ptr TCP_ICW_LEVEL
    TCP_ICW_PARAMETERS struct
      Level TCP_ICW_LEVEL ?
    TCP_ICW_PARAMETERS ends
    _TCP_ICW_PARAMETERS typedef TCP_ICW_PARAMETERS
    PTCP_ICW_PARAMETERS typedef ptr TCP_ICW_PARAMETERS
    TCP_ACK_FREQUENCY_PARAMETERS struct
      TcpDelayedAckFrequency UCHAR ?
    TCP_ACK_FREQUENCY_PARAMETERS ends
    _TCP_ACK_FREQUENCY_PARAMETERS typedef TCP_ACK_FREQUENCY_PARAMETERS
    PTCP_ACK_FREQUENCY_PARAMETERS typedef ptr TCP_ACK_FREQUENCY_PARAMETERS
    if (NTDDI_VERSION ge NTDDI_WIN10_RS2)
      TCP_INFO_v0 struct
        State TCPSTATE ?
        Mss ULONG ?
        ConnectionTimeMs ULONG64 ?
        TimestampsEnabled BOOLEAN ?
        RttUs ULONG ?
        MinRttUs ULONG ?
        BytesInFlight ULONG ?
        Cwnd ULONG ?
        SndWnd ULONG ?
        RcvWnd ULONG ?
        RcvBuf ULONG ?
        BytesOut ULONG64 ?
        BytesIn ULONG64 ?
        BytesReordered ULONG ?
        BytesRetrans ULONG ?
        FastRetrans ULONG ?
        DupAcksIn ULONG ?
        TimeoutEpisodes ULONG ?
        SynRetrans UCHAR ?
      TCP_INFO_v0 ends
      _TCP_INFO_v0 typedef TCP_INFO_v0
      PTCP_INFO_v0 typedef ptr TCP_INFO_v0
    endif
    if (NTDDI_VERSION ge NTDDI_WIN10_RS5)
      TCP_INFO_v1 struct
        State TCPSTATE ?
        Mss ULONG ?
        ConnectionTimeMs ULONG64 ?
        TimestampsEnabled BOOLEAN ?
        RttUs ULONG ?
        MinRttUs ULONG ?
        BytesInFlight ULONG ?
        Cwnd ULONG ?
        SndWnd ULONG ?
        RcvWnd ULONG ?
        RcvBuf ULONG ?
        BytesOut ULONG64 ?
        BytesIn ULONG64 ?
        BytesReordered ULONG ?
        BytesRetrans ULONG ?
        FastRetrans ULONG ?
        DupAcksIn ULONG ?
        TimeoutEpisodes ULONG ?
        SynRetrans UCHAR ?
        SndLimTransRwin ULONG ?
        SndLimTimeRwin ULONG ?
        SndLimBytesRwin ULONG64 ?
        SndLimTransCwnd ULONG ?
        SndLimTimeCwnd ULONG ?
        SndLimBytesCwnd ULONG64 ?
        SndLimTransSnd ULONG ?
        SndLimTimeSnd ULONG ?
        SndLimBytesSnd ULONG64 ?
      TCP_INFO_v1 ends
      _TCP_INFO_v1 typedef TCP_INFO_v1
      PTCP_INFO_v1 typedef ptr TCP_INFO_v1
    endif
    SIO_ACQUIRE_PORT_RESERVATION equ _WSAIOW(IOC_VENDOR, 100)
    SIO_RELEASE_PORT_RESERVATION equ _WSAIOW(IOC_VENDOR, 101)
    SIO_ASSOCIATE_PORT_RESERVATION equ _WSAIOW(IOC_VENDOR, 102)
    INET_PORT_RANGE struct
      StartPort USHORT ?
      NumberOfPorts USHORT ?
    INET_PORT_RANGE ends
    _INET_PORT_RANGE typedef INET_PORT_RANGE
    PINET_PORT_RANGE typedef ptr INET_PORT_RANGE
    INET_PORT_RESERVATION typedef INET_PORT_RANGE
    PINET_PORT_RESERVATION typedef ptr INET_PORT_RANGE
    INET_PORT_RESERVATION_TOKEN struct
      Token ULONG64 ?
    INET_PORT_RESERVATION_TOKEN ends
    PINET_PORT_RESERVATION_TOKEN typedef ptr INET_PORT_RESERVATION_TOKEN
    INVALID_PORT_RESERVATION_TOKEN equ (0)
    INET_PORT_RESERVATION_INSTANCE struct
      ;[...]
      INET_PORT_RESERVATION <>
      INET_PORT_RESERVATION_TOKEN <>
    INET_PORT_RESERVATION_INSTANCE ends
    PINET_PORT_RESERVATION_INSTANCE typedef ptr INET_PORT_RESERVATION_INSTANCE
    INET_PORT_RESERVATION_INFORMATION struct
      OwningPid ULONG ?
    INET_PORT_RESERVATION_INFORMATION ends
    PINET_PORT_RESERVATION_INFORMATION typedef ptr INET_PORT_RESERVATION_INFORMATION
    ifdef _WS2DEF_
      if (NTDDI_VERSION ge NTDDI_VISTA)
        if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_SYSTEM or WINAPI_PARTITION_GAMES)
          _SECURE_SOCKET_TYPES_DEFINED_ equ <>
          SIO_SET_SECURITY equ _WSAIOW(IOC_VENDOR, 200)
          SIO_QUERY_SECURITY equ _WSAIORW(IOC_VENDOR, 201)
          SIO_SET_PEER_TARGET_NAME equ _WSAIOW(IOC_VENDOR, 202)
          SIO_DELETE_PEER_TARGET_NAME equ _WSAIOW(IOC_VENDOR, 203)
          SIO_QUERY_WFP_CONNECTION_REDIRECT_RECORDS equ _WSAIOW(IOC_VENDOR, 220)
          SIO_QUERY_WFP_CONNECTION_REDIRECT_CONTEXT equ _WSAIOW(IOC_VENDOR, 221)
          SIO_SET_WFP_CONNECTION_REDIRECT_RECORDS equ _WSAIOW(IOC_VENDOR, 222)
          SIO_SOCKET_USAGE_NOTIFICATION equ _WSAIOW(IOC_VENDOR, 204)
          SOCKET_USAGE_TYPE typedef SDWORD
          SYSTEM_CRITICAL_SOCKET equ 1
          _SOCKET_USAGE_TYPE typedef SOCKET_USAGE_TYPE

          SOCKET_SECURITY_PROTOCOL typedef SDWORD
          SOCKET_SECURITY_PROTOCOL_DEFAULT equ 0
          SOCKET_SECURITY_PROTOCOL_IPSEC equ 1
          H2I_EnumNext = 2
          if (NTDDI_VERSION ge NTDDI_WIN7)
            SOCKET_SECURITY_PROTOCOL_IPSEC2 equ 2
            H2I_EnumNext = 3
          endif
          SOCKET_SECURITY_PROTOCOL_INVALID equ H2I_EnumNext
          _SOCKET_SECURITY_PROTOCOL typedef SOCKET_SECURITY_PROTOCOL

          SOCKET_SETTINGS_GUARANTEE_ENCRYPTION equ 1h
          SOCKET_SETTINGS_ALLOW_INSECURE equ 2h
          SOCKET_SECURITY_SETTINGS struct
            SecurityProtocol SOCKET_SECURITY_PROTOCOL ?
            SecurityFlags ULONG ?
          SOCKET_SECURITY_SETTINGS ends
          _SOCKET_SECURITY_SETTINGS typedef SOCKET_SECURITY_SETTINGS
          SOCKET_SETTINGS_IPSEC_SKIP_FILTER_INSTANTIATION equ 1h
          if (NTDDI_VERSION ge NTDDI_WIN7)
            SOCKET_SETTINGS_IPSEC_OPTIONAL_PEER_NAME_VERIFICATION equ 2h
            SOCKET_SETTINGS_IPSEC_ALLOW_FIRST_INBOUND_PKT_UNENCRYPTED equ 4h
            SOCKET_SETTINGS_IPSEC_PEER_NAME_IS_RAW_FORMAT equ 8h
          endif
          SOCKET_SECURITY_SETTINGS_IPSEC struct
            SecurityProtocol SOCKET_SECURITY_PROTOCOL ?
            SecurityFlags ULONG ?
            IpsecFlags ULONG ?
            AuthipMMPolicyKey GUID <>
            AuthipQMPolicyKey GUID <>
            Reserved GUID <>
            Reserved2 UINT64 ?
            UserNameStringLen ULONG ?
            DomainNameStringLen ULONG ?
            PasswordStringLen ULONG ?
            AllStrings wchar_t 0 dup (?)
          SOCKET_SECURITY_SETTINGS_IPSEC ends
          _SOCKET_SECURITY_SETTINGS_IPSEC typedef SOCKET_SECURITY_SETTINGS_IPSEC
          SOCKET_PEER_TARGET_NAME struct
            SecurityProtocol SOCKET_SECURITY_PROTOCOL ?
            PeerAddress SOCKADDR_STORAGE <>
            PeerTargetNameStringLen ULONG ?
            AllStrings wchar_t 0 dup (?)
          SOCKET_PEER_TARGET_NAME ends
          _SOCKET_PEER_TARGET_NAME typedef SOCKET_PEER_TARGET_NAME
          SOCKET_SECURITY_QUERY_TEMPLATE struct
            SecurityProtocol SOCKET_SECURITY_PROTOCOL ?
            PeerAddress SOCKADDR_STORAGE <>
            PeerTokenAccessMask ULONG ?
          SOCKET_SECURITY_QUERY_TEMPLATE ends
          _SOCKET_SECURITY_QUERY_TEMPLATE typedef SOCKET_SECURITY_QUERY_TEMPLATE
          if (NTDDI_VERSION ge NTDDI_WIN7)
            SOCKET_QUERY_IPSEC2_ABORT_CONNECTION_ON_FIELD_CHANGE equ 1h
            SOCKET_QUERY_IPSEC2_FIELD_MASK_MM_SA_ID equ 1h
            SOCKET_QUERY_IPSEC2_FIELD_MASK_QM_SA_ID equ 2h
            SOCKET_SECURITY_QUERY_TEMPLATE_IPSEC2 struct
              SecurityProtocol SOCKET_SECURITY_PROTOCOL ?
              PeerAddress SOCKADDR_STORAGE <>
              PeerTokenAccessMask ULONG ?
              Flags ULONG ?
              FieldMask ULONG ?
            SOCKET_SECURITY_QUERY_TEMPLATE_IPSEC2 ends
            _SOCKET_SECURITY_QUERY_TEMPLATE_IPSEC2 typedef SOCKET_SECURITY_QUERY_TEMPLATE_IPSEC2
          endif
          SOCKET_INFO_CONNECTION_SECURED equ 1h
          SOCKET_INFO_CONNECTION_ENCRYPTED equ 2h
          SOCKET_INFO_CONNECTION_IMPERSONATED equ 4h
          SOCKET_SECURITY_QUERY_INFO struct
            SecurityProtocol SOCKET_SECURITY_PROTOCOL ?
            Flags ULONG ?
            PeerApplicationAccessTokenHandle UINT64 ?
            PeerMachineAccessTokenHandle UINT64 ?
          SOCKET_SECURITY_QUERY_INFO ends
          _SOCKET_SECURITY_QUERY_INFO typedef SOCKET_SECURITY_QUERY_INFO
          if (NTDDI_VERSION ge NTDDI_WIN7)
            SOCKET_SECURITY_QUERY_INFO_IPSEC2 struct
              SecurityProtocol SOCKET_SECURITY_PROTOCOL ?
              Flags ULONG ?
              PeerApplicationAccessTokenHandle UINT64 ?
              PeerMachineAccessTokenHandle UINT64 ?
              MmSaId UINT64 ?
              QmSaId UINT64 ?
              NegotiationWinerr UINT32 ?
              SaLookupContext GUID <>
            SOCKET_SECURITY_QUERY_INFO_IPSEC2 ends
            _SOCKET_SECURITY_QUERY_INFO_IPSEC2 typedef SOCKET_SECURITY_QUERY_INFO_IPSEC2
          endif
          SIO_QUERY_WFP_ALE_ENDPOINT_HANDLE equ _WSAIOR(IOC_VENDOR, 205)
        endif
        SIO_QUERY_RSS_SCALABILITY_INFO equ _WSAIOR(IOC_VENDOR, 210)
        RSS_SCALABILITY_INFO struct
          RssEnabled BOOLEAN ?
        RSS_SCALABILITY_INFO ends
        _RSS_SCALABILITY_INFO typedef RSS_SCALABILITY_INFO
        PRSS_SCALABILITY_INFO typedef ptr RSS_SCALABILITY_INFO
      endif
      IN4_CLASSA macro i
        exitm <(((i) and 00000080h) eq 0)>
      endm
      IN4_CLASSB macro i
        exitm <(((i) and 000000c0h) eq 00000080h)>
      endm
      IN4_CLASSC macro i
        exitm <(((i) and 000000e0h) eq 000000c0h)>
      endm
      IN4_CLASSD macro i
        exitm <(((i) and 000000f0h) eq 000000e0h)>
      endm
      IN4_MULTICAST macro i
        exitm <IN4_CLASSD(i)>
      endm
      IN4ADDR_ANY equ <INADDR_ANY>
      IN4ADDR_LOOPBACK equ 0100007fh
      IN4ADDR_BROADCAST equ <INADDR_BROADCAST>
      IN4ADDR_NONE equ <INADDR_NONE>
      IN4ADDR_ANY_INIT equ { 0 }
      IN4ADDR_LOOPBACK_INIT equ { 7fh, 0, 0, 1 }
      IN4ADDR_BROADCAST_INIT equ { 0ffh, 0ffh, 0ffh, 0ffh }
      IN4ADDR_ALLNODESONLINK_INIT equ { 0e0h, 0, 0, 1 }
      IN4ADDR_ALLROUTERSONLINK_INIT equ { 0e0h, 0, 0, 2 }
      IN4ADDR_ALLIGMPV3ROUTERSONLINK_INIT equ { 0e0h, 0, 0, 16h }
      IN4ADDR_ALLTEREDONODESONLINK_INIT equ { 0e0h, 0, 0, 0fdh }
      IN4ADDR_LINKLOCALPREFIX_INIT equ { 0a9h, 0feh, }
      IN4ADDR_MULTICASTPREFIX_INIT equ { 0e0h, }
      IN4ADDR_LOOPBACKPREFIX_LENGTH equ 8
      IN4ADDR_LINKLOCALPREFIX_LENGTH equ 16
      IN4ADDR_MULTICASTPREFIX_LENGTH equ 4
      if (NTDDI_VERSION ge NTDDI_WIN2KSP1)
        IN4_ADDR_EQUAL proto WIN_STD_CALL_CONV :ptr IN_ADDR, :ptr IN_ADDR
        IN4_UNALIGNED_ADDR_EQUAL proto WIN_STD_CALL_CONV :ptr IN_ADDR, :ptr IN_ADDR
        IN4_IS_ADDR_UNSPECIFIED proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_UNSPECIFIED proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_LOOPBACK proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_LOOPBACK proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_BROADCAST proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_BROADCAST proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_MULTICAST proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_MULTICAST proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_LINKLOCAL proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_LINKLOCAL proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_SITELOCAL proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_SITELOCAL equ <IN4_IS_ADDR_SITELOCAL>
        IN4_IS_ADDR_RFC1918 proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_RFC1918 proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_MC_LINKLOCAL proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_MC_ADMINLOCAL proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_ADDR_MC_SITELOCAL proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4ADDR_SETSOCKADDR proto WIN_STD_CALL_CONV :PSOCKADDR_IN, :ptr IN_ADDR, :USHORT
        IN4ADDR_SETANY proto WIN_STD_CALL_CONV :PSOCKADDR_IN
        IN4ADDR_SETLOOPBACK proto WIN_STD_CALL_CONV :PSOCKADDR_IN
        IN4ADDR_ISANY proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN
        IN4ADDR_ISLOOPBACK proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN
        IN4ADDR_SCOPE_ID proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN
        IN4ADDR_ISEQUAL proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN, :ptr SOCKADDR_IN
        IN4ADDR_ISUNSPECIFIED proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN
        INET_IS_ALIGNED macro Pointer, Type_
          exitm <((Pointer and (__builtin_alignof (Type_) - 1)) eq 0)>
        endm
        Ipv4UnicastAddressScope proto WIN_STD_CALL_CONV :ptr UCHAR
        Ipv4MulticastAddressScope proto WIN_STD_CALL_CONV :ptr UCHAR
        Ipv4AddressScope proto WIN_STD_CALL_CONV :ptr UCHAR
        Ipv4AddressType proto WIN_STD_CALL_CONV :ptr UCHAR
        IN4_UNCANONICALIZE_SCOPE_ID proto WIN_STD_CALL_CONV :ptr IN_ADDR, :ptr SCOPE_ID
        IN4_IS_ADDR_6TO4ELIGIBLE proto WIN_STD_CALL_CONV :ptr IN_ADDR
        IN4_IS_UNALIGNED_ADDR_6TO4ELIGIBLE proto WIN_STD_CALL_CONV :ptr IN_ADDR
      endif
      ifdef _WS2IPDEF_
        ;[...]
        IN6_PREFIX_EQUAL proto WIN_STD_CALL_CONV :ptr IN6_ADDR, :ptr IN6_ADDR, :UINT8
        IN6_IS_ADDR_ALLNODESONNODE proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_IS_ADDR_ALLNODESONLINK proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_IS_ADDR_ALLROUTERSONLINK proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_IS_ADDR_SOLICITEDNODE proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_IS_ADDR_ISATAP proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_IS_ADDR_6TO4 proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_IS_ADDR_TEREDO proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6ADDR_ISV4MAPPED proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN6
        IN6ADDR_ISISATAP proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN6
        IN6ADDR_IS6TO4 proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN6
        IN6ADDR_ISTEREDO proto WIN_STD_CALL_CONV :ptr SOCKADDR_IN6
        IN6_GET_ADDR_V4MAPPED proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_GET_ADDR_V4COMPAT proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_EXTRACT_V4ADDR_FROM_ISATAP proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_EXTRACT_V4ADDR_FROM_6TO4 proto WIN_STD_CALL_CONV :ptr IN6_ADDR
        IN6_SET_ADDR_V4MAPPED proto WIN_STD_CALL_CONV :PIN6_ADDR, :ptr IN_ADDR
        IN6_SET_ADDR_V4COMPAT proto WIN_STD_CALL_CONV :PIN6_ADDR, :ptr IN_ADDR
        IN6_SET_ADDR_SOLICITEDNODE proto WIN_STD_CALL_CONV :PIN6_ADDR, :ptr IN6_ADDR
        IN6_SET_ISATAP_IDENTIFIER proto WIN_STD_CALL_CONV :ptr IN6_ADDR, :ptr IN_ADDR
        IN6_SET_6TO4_PREFIX proto WIN_STD_CALL_CONV :ptr IN6_ADDR, :ptr IN_ADDR
        Ipv6UnicastAddressScope proto WIN_STD_CALL_CONV :ptr UCHAR
        IN6_MULTICAST_SCOPE proto WIN_STD_CALL_CONV :ptr UCHAR
        Ipv6AddressScope proto WIN_STD_CALL_CONV :ptr UCHAR
        Ipv6AddressType proto WIN_STD_CALL_CONV :ptr UCHAR
        IN6_UNCANONICALIZE_SCOPE_ID proto WIN_STD_CALL_CONV :ptr IN6_ADDR, :ptr SCOPE_ID
        if (NTDDI_VERSION ge NTDDI_VISTA)
          IN6ADDR_SETSOCKADDR proto WIN_STD_CALL_CONV :PSOCKADDR_IN6, :ptr IN6_ADDR, :SCOPE_ID, :USHORT
          IN6ADDR_SETV4MAPPED proto WIN_STD_CALL_CONV :PSOCKADDR_IN6, :ptr IN_ADDR, :SCOPE_ID, :USHORT
        endif
        INET_ADDR_EQUAL proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr VOID, :ptr VOID
        INET_UNALIGNED_ADDR_EQUAL proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr VOID, :ptr VOID
        INET_IS_ADDR_UNSPECIFIED proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr VOID
        INET_IS_UNALIGNED_ADDR_UNSPECIFIED proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr VOID
        INET_IS_ADDR_LOOPBACK proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr VOID
        INET_IS_ADDR_BROADCAST proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr VOID
        INET_IS_ADDR_MULTICAST proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr VOID
        INET_ADDR_UNSPECIFIED proto WIN_STD_CALL_CONV :ADDRESS_FAMILY
        INET_SET_ADDRESS proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :PUCHAR, :ptr UCHAR
        INET_ADDR_LENGTH proto WIN_STD_CALL_CONV :ADDRESS_FAMILY
        INET_SOCKADDR_LENGTH proto WIN_STD_CALL_CONV :ADDRESS_FAMILY
        if (NTDDI_VERSION ge NTDDI_VISTA)
          INETADDR_SETSOCKADDR proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :PSOCKADDR, :ptr VOID, :SCOPE_ID, :USHORT
        endif
        INETADDR_SETANY proto WIN_STD_CALL_CONV :PSOCKADDR
        INETADDR_SETLOOPBACK proto WIN_STD_CALL_CONV :PSOCKADDR
        INETADDR_ISANY proto WIN_STD_CALL_CONV :ptr SOCKADDR
        INETADDR_ISLOOPBACK proto WIN_STD_CALL_CONV :ptr SOCKADDR
        INETADDR_ISV4MAPPED proto WIN_STD_CALL_CONV :ptr SOCKADDR
        NL_ADDR_EQUAL proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :SCOPE_ID, :ptr UCHAR, :SCOPE_ID, :ptr UCHAR
        NL_IS_ADDR_UNSPECIFIED proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :SCOPE_ID, :ptr UCHAR
        INETADDR_ISEQUAL proto WIN_STD_CALL_CONV :ptr SOCKADDR, :ptr SOCKADDR
        INETADDR_ISUNSPECIFIED proto WIN_STD_CALL_CONV :ptr SOCKADDR
        if (NTDDI_VERSION ge NTDDI_VISTA)
          INETADDR_SCOPE_ID proto WIN_STD_CALL_CONV :ptr SOCKADDR
        endif
        INETADDR_PORT proto WIN_STD_CALL_CONV :ptr SOCKADDR
        INETADDR_ADDRESS proto WIN_STD_CALL_CONV :ptr SOCKADDR
        INETADDR_SET_PORT proto WIN_STD_CALL_CONV :PSOCKADDR, :USHORT
        INETADDR_SET_ADDRESS proto WIN_STD_CALL_CONV :PSOCKADDR, :ptr UCHAR
        INET_UNCANONICALIZE_SCOPE_ID proto WIN_STD_CALL_CONV :ADDRESS_FAMILY, :ptr UCHAR, :ptr SCOPE_ID
      endif
    endif
    ifndef __IP2STRING__
      ifndef __IP2STRING__
      __IP2STRING__ equ <>
      endif
      if (NTDDI_VERSION ge NTDDI_VISTA)
        ifdef _WS2DEF_
          if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
            @DefProto DllImport, RtlIpv4AddressToStringA, WIN_STD_CALL_CONV,, <:ptr in_addr, :PSTR>, 8
            @DefProto DllImport, RtlIpv4AddressToStringExA, WIN_STD_CALL_CONV,, <:ptr in_addr, :USHORT, :PSTR, :PULONG>, 16
            @DefProto DllImport, RtlIpv4AddressToStringW, WIN_STD_CALL_CONV,, <:ptr in_addr, :PWSTR>, 8
            @DefProto DllImport, RtlIpv4AddressToStringExW, WIN_STD_CALL_CONV,, <:ptr in_addr, :USHORT, :PWSTR, :PULONG>, 16
            @DefProto DllImport, RtlIpv4StringToAddressA, WIN_STD_CALL_CONV,, <:PCSTR, :BOOLEAN, :ptr PCSTR, :ptr in_addr>, 16
            @DefProto DllImport, RtlIpv4StringToAddressExA, WIN_STD_CALL_CONV,, <:PCSTR, :BOOLEAN, :ptr in_addr, :PUSHORT>, 16
            @DefProto DllImport, RtlIpv4StringToAddressW, WIN_STD_CALL_CONV,, <:PCWSTR, :BOOLEAN, :ptr LPCWSTR, :ptr in_addr>, 16
            @DefProto DllImport, RtlIpv4StringToAddressExW, WIN_STD_CALL_CONV,, <:PCWSTR, :BOOLEAN, :ptr in_addr, :PUSHORT>, 16
            ifdef UNICODE
              ifndef RtlIpv4AddressToString
              RtlIpv4AddressToString equ <RtlIpv4AddressToStringW>
              endif
              ifndef RtlIpv4StringToAddress
              RtlIpv4StringToAddress equ <RtlIpv4StringToAddressW>
              endif
              ifndef RtlIpv4AddressToStringEx
              RtlIpv4AddressToStringEx equ <RtlIpv4AddressToStringExW>
              endif
              ifndef RtlIpv4StringToAddressEx
              RtlIpv4StringToAddressEx equ <RtlIpv4StringToAddressExW>
              endif
            else
              ifndef RtlIpv4AddressToString
              RtlIpv4AddressToString equ <RtlIpv4AddressToStringA>
              endif
              ifndef RtlIpv4StringToAddress
              RtlIpv4StringToAddress equ <RtlIpv4StringToAddressA>
              endif
              ifndef RtlIpv4AddressToStringEx
              RtlIpv4AddressToStringEx equ <RtlIpv4AddressToStringExA>
              endif
              ifndef RtlIpv4StringToAddressEx
              RtlIpv4StringToAddressEx equ <RtlIpv4StringToAddressExA>
              endif
            endif
          endif
        endif
        ifdef _WS2IPDEF_
          if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
            @DefProto DllImport, RtlIpv6AddressToStringA, WIN_STD_CALL_CONV,, <:ptr in6_addr, :PSTR>, 8
            @DefProto DllImport, RtlIpv6AddressToStringExA, WIN_STD_CALL_CONV,, <:ptr in6_addr, :ULONG, :USHORT, :PSTR, :PULONG>, 20
            @DefProto DllImport, RtlIpv6AddressToStringW, WIN_STD_CALL_CONV,, <:ptr in6_addr, :PWSTR>, 8
            @DefProto DllImport, RtlIpv6AddressToStringExW, WIN_STD_CALL_CONV,, <:ptr in6_addr, :ULONG, :USHORT, :PWSTR, :PULONG>, 20
            @DefProto DllImport, RtlIpv6StringToAddressA, WIN_STD_CALL_CONV,, <:PCSTR, :ptr PCSTR, :ptr in6_addr>, 12
            @DefProto DllImport, RtlIpv6StringToAddressExA, WIN_STD_CALL_CONV,, <:PCSTR, :ptr in6_addr, :PULONG, :PUSHORT>, 16
            @DefProto DllImport, RtlIpv6StringToAddressW, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr PCWSTR, :ptr in6_addr>, 12
            @DefProto DllImport, RtlIpv6StringToAddressExW, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr in6_addr, :PULONG, :PUSHORT>, 16
            ifdef UNICODE
              ifndef RtlIpv6AddressToString
              RtlIpv6AddressToString equ <RtlIpv6AddressToStringW>
              endif
              ifndef RtlIpv6StringToAddress
              RtlIpv6StringToAddress equ <RtlIpv6StringToAddressW>
              endif
              ifndef RtlIpv6StringToAddressEx
              RtlIpv6StringToAddressEx equ <RtlIpv6StringToAddressExW>
              endif
              ifndef RtlIpv6AddressToStringEx
              RtlIpv6AddressToStringEx equ <RtlIpv6AddressToStringExW>
              endif
            else
              ifndef RtlIpv6AddressToString
              RtlIpv6AddressToString equ <RtlIpv6AddressToStringA>
              endif
              ifndef RtlIpv6StringToAddress
              RtlIpv6StringToAddress equ <RtlIpv6StringToAddressA>
              endif
              ifndef RtlIpv6StringToAddressEx
              RtlIpv6StringToAddressEx equ <RtlIpv6StringToAddressExA>
              endif
              ifndef RtlIpv6AddressToStringEx
              RtlIpv6AddressToStringEx equ <RtlIpv6AddressToStringExA>
              endif
            endif
          endif
        endif
        ifdef _WS2DEF_
          if WINAPI_FAMILY_PARTITION(WINAPI_PARTITION_DESKTOP or WINAPI_PARTITION_APP or WINAPI_PARTITION_SYSTEM)
            ;DL_EUI48 typedef _DL_EUI48 (written after _DL_EUI48)
            PDL_EUI48 typedef ptr _DL_EUI48
            @DefProto DllImport, RtlEthernetAddressToStringA, WIN_STD_CALL_CONV,, <:ptr DL_EUI48, :PSTR>, 8
            @DefProto DllImport, RtlEthernetAddressToStringW, WIN_STD_CALL_CONV,, <:ptr DL_EUI48, :PWSTR>, 8
            @DefProto DllImport, RtlEthernetStringToAddressA, WIN_STD_CALL_CONV,, <:PCSTR, :ptr PCSTR, :ptr DL_EUI48>, 12
            @DefProto DllImport, RtlEthernetStringToAddressW, WIN_STD_CALL_CONV,, <:PCWSTR, :ptr LPCWSTR, :ptr DL_EUI48>, 12
            ifdef UNICODE
              ifndef RtlEthernetAddressToString
              RtlEthernetAddressToString equ <RtlEthernetAddressToStringW>
              endif
              ifndef RtlEthernetStringToAddress
              RtlEthernetStringToAddress equ <RtlEthernetStringToAddressW>
              endif
            else
              ifndef RtlEthernetAddressToString
              RtlEthernetAddressToString equ <RtlEthernetAddressToStringA>
              endif
              ifndef RtlEthernetStringToAddress
              RtlEthernetStringToAddress equ <RtlEthernetStringToAddressA>
              endif
            endif
          endif
        endif
      endif
    endif
    ;[...]
    ifdef MSTCPIPDEF_ASSERT_UNDEFINED
    endif
    ;[...]
  endif
endif
