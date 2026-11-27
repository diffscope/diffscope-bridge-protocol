#ifndef DIFFSCOPE_BRIDGE_PROTOCOL_H
#define DIFFSCOPE_BRIDGE_PROTOCOL_H

#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

/**
 * @file DiffScopeBridgeProtocol.h
 * @brief Wire types and constants for the DiffScope Audio Bridge protocol.
 *
 * The control channel carries requests, replies, and server events in a local byte stream.
 * The audio channel uses AudioRequestV1 as the iceoryx2 request payload,
 * AudioReplyHeaderV1 as the response user header, and a slice of AudioSampleV1 as the reply payload.
 *
 * All multibyte integers and IEEE 754 values use little-endian byte order. Field comments give
 * offsets in bytes. Flexible array members use a compiler extension. Use their offsets to
 * locate the tails and read control fields individually from the byte stream. Text lengths
 * count UTF-8 bytes and exclude a terminator. Adjacent tail fields have no padding.
 * Boolean fields use 0 or 1.
 *
 * | Opcode | Request body | Success reply or event body |
 * | --- | --- | --- |
 * | Attach | AttachRequestV1 | AttachReplyV1 |
 * | Ping, Detach, ReleaseAudio, RevealProject | Empty | Empty |
 * | ConfigureAudio | ConfigureAudioRequestV1 | ConfigureAudioReplyV1 |
 * | Transport | TransportRequestV1 | Empty |
 * | BeginOffline, EndOffline | Empty | AudioGenerationReplyV1 |
 * | SetEditorVisible | SetEditorVisibleRequestV1 | Empty |
 * | SaveState | Empty | SaveStateReplyV1 |
 * | RestoreState | RestoreStateRequestV1 | Empty |
 * | ProjectAction | ProjectActionRequestV1 | ProjectActionReplyV1 |
 * | Status | Server event | StatusEventV1 |
 *
 * Every error reply uses ControlErrorReplyV1. An empty body occupies zero bytes.
 */
/** The version negotiated by the Attach control request. */
inline constexpr std::uint16_t BridgeControlVersionV1 = 1;
/** The audio ABI version negotiated independently by the Attach request. */
inline constexpr std::uint16_t BridgeAudioAbiV1 = 1;
/** Maximum number of output channels in one audio stream. */
inline constexpr std::uint8_t BridgeMaxAudioChannels = 32;
/** The version of the persisted bridge state packet. */
inline constexpr std::uint16_t BridgeStateVersionV1 = 1;
/** The generation value used if no audio generation is published. */
inline constexpr std::uint32_t BridgeNoAudioGeneration = 0;
/** The request identifier used by server events. */
inline constexpr std::uint64_t BridgeEventRequestId = 0;
/** The byte length of an empty control body. */
inline constexpr std::uint32_t BridgeEmptyBodyBytes = 0;

/**
 * @brief The fixed control endpoint name.
 *
 * On Windows, append the name to the local named pipe prefix `\\.\pipe\`.
 * On Linux, join the name with the directory specified by `XDG_RUNTIME_DIR`.
 * On macOS, join the name with the directory returned by
 * `confstr(_CS_DARWIN_USER_TEMP_DIR)`.
 */
inline constexpr char BridgeControlEndpointName[] = "diffscope-bridge.sock";

/** The iceoryx2 Request/Response service name prefix. Append the audio port token. */
inline constexpr char BridgeAudioServicePrefix[] = "DiffScope/Bridge/Audio/";
/** The iceoryx2 Event service name prefix. Append the same audio port token. */
inline constexpr char BridgeWakeServicePrefix[] = "DiffScope/Bridge/Wake/";
/** The size in bytes of the random token generated for each new set of audio ports. */
inline constexpr std::size_t BridgeAudioPortTokenBytes = 16;
/** The number of lowercase hexadecimal digits in the encoded port token. */
inline constexpr std::size_t BridgeAudioPortTokenHexDigits = 2 * BridgeAudioPortTokenBytes;

/**
 * @brief Control request and event opcode.
 *
 * The opcode selects the body layout together with the frame flags. A reply echoes the
 * opcode of its request. A server event uses the opcode of the event.
 */
enum class ControlOpcode : std::uint16_t {
    Attach = 1,           ///< Binds an instance to a project window and negotiates session state.
    Ping = 2,             ///< Requests a heartbeat reply.
    Detach = 3,           ///< Ends the session and closes the associated project window.
    ConfigureAudio = 4,   ///< Creates an audio port for the negotiated format.
    ReleaseAudio = 5,     ///< Retires the current audio port and releases render ownership.
    Transport = 6,        ///< Reports host transport state and issues local transport commands.
    BeginOffline = 7,     ///< Starts an offline render batch.
    EndOffline = 8,       ///< Ends or cancels the current offline render batch.
    SetEditorVisible = 9, ///< Sets the DiffScope project window visibility.
    RevealProject = 10,   ///< Shows the DiffScope project window and requests activation.
    SaveState = 11,       ///< Saves the project and returns a complete state packet.
    RestoreState = 12,    ///< Restores a complete project state packet.
    Status = 13,          ///< Reports project, audio, window, and error status.
    ProjectAction = 15,  ///< Performs a user-initiated project operation.
};

/**
 * @brief Control frame type flags.
 *
 * A request sets flags to zero. A successful reply sets Reply. An error reply sets
 * Reply | Error. A server event sets Event. All other bits are zero.
 */
enum class ControlFrameFlag : std::uint16_t {
    Reply = 0x0001, ///< The frame is a reply to a request.
    Error = 0x0002, ///< The reply reports an error and uses the error reply body layout.
    Event = 0x0004, ///< The frame is a server event with a zero request identifier.
};

/** The error code in a control error reply or status body. */
enum class ControlErrorCode : std::uint16_t {
    None = 0,
    InvalidRequest = 1,
    Incompatible = 2,
    Busy = 3,
    InvalidState = 4,
    TransportOwnedByHost = 5,
    NeedsProjectPath = 6,
    StateTooLarge = 7,
    PathInUse = 8,
    NeedsConfirmation = 9,
    ReadFailed = 10,
    LoadFailed = 11,
    WriteFailed = 12,
    PreparationFailed = 13,
    SourceUnavailable = 14,
    Cancelled = 15,
    AudioUnavailable = 16,
};

/**
 * @brief Storage mode recorded in a state packet.
 */
enum class BridgeStateKind : std::uint8_t {
    ExternalFile = 1, ///< The state payload is a UTF-8 absolute project file path.
    HostState = 2,    ///< The state payload is an OpenDSPX project snapshot.
};

/** A project operation initiated in the Bridge editor. */
enum class ProjectAction : std::uint8_t {
    LinkFile = 1,     ///< Opens and associates an existing project file.
    ImportToHost = 2, ///< Opens an existing file as a project stored by the host.
    SaveToFile = 3,   ///< Saves the current host-stored project to its first associated file.
    StoreInHost = 4,  ///< Releases the current file association and retains the live project.
};

/**
 * @brief Host transport state reported in a Transport request.
 */
enum class HostTransportState : std::uint8_t {
    Unknown = 0, ///< The host transport state is unavailable.
    Stopped = 1, ///< The host transport is stopped.
    Playing = 2, ///< The host transport is playing.
};

/**
 * @brief Local transport command issued by the host.
 *
 * Local commands control preview through the host output while the realtime transport is stopped.
 * A command issued while the host drives the timeline or performs offline rendering is rejected
 * with ControlErrorCode::TransportOwnedByHost.
 */
enum class LocalTransportCommand : std::uint8_t {
    None = 0,  ///< Reports host state without a local command.
    Play = 1,  ///< Starts local preview playback.
    Pause = 2, ///< Pauses local preview playback.
    Stop = 3,  ///< Stops local preview playback.
    Seek = 4,  ///< Seeks local preview to the requested project position.
};

/** The outcome or current progress of project loading. */
enum class ProjectLoadState : std::uint8_t {
    Ready = 0,
    Loading = 1,
    LoadFailed = 2,
};

/**
 * @brief The current audio port and render session state.
 *
 * Idle indicates a configured port without a render session ready to serve blocks.
 */
enum class AudioPortState : std::uint8_t {
    Unconfigured = 0,
    Idle = 1,
    RealtimeReady = 2,
    OfflinePreparing = 3,
    OfflineReady = 4,
};

/**
 * @brief Control frame header that carries a request, reply, or event body.
 *
 * The frame header is 16 bytes. The body occupies the following bodyBytes bytes. A request
 * identifier is nonzero and increases with each request on the connection. A reply echoes
 * the request identifier and opcode. An event uses BridgeEventRequestId.
 *
 * The receiver validates bodyBytes against the layout selected by opcode and flags. An empty
 * body has a zero bodyBytes value. A fixed body has its exact size. A variable-length body is
 * validated by its length fields and by the remaining body bytes.
 */
struct ControlFrameV1 {
    std::uint32_t bodyBytes; ///< 0: Number of body bytes that follow the frame header.
    ControlOpcode opcode;    ///< 4: Request or event opcode. A reply echoes the request opcode.
    std::uint16_t flags;     ///< 6: ControlFrameFlag bitmask. Other bits are zero.
    std::uint64_t requestId; ///< 8: Request identifier. Zero for events. Replies echo it.
    std::uint8_t body[];     ///< 16: Body whose layout is selected by opcode and flags.
};

/**
 * @brief State packet carried by Attach, RestoreState, SaveState, and ProjectAction bodies.
 *
 * The packet is the complete body of a RestoreState request and the complete body of a
 * SaveState or ProjectAction success reply. The packet is also appended to the fixed fields of AttachRequestV1.
 * The packet length equals the remaining body bytes and is at least 4 bytes.
 *
 * The receiver rejects the packet with ControlErrorCode::InvalidState if the version, kind,
 * or reserved field is invalid. The receiver rejects the packet with
 * ControlErrorCode::StateTooLarge if its length exceeds the negotiated maxStateBytes.
 */
struct BridgeStatePacketV1 {
    std::uint16_t version;  ///< 0: Packet version. Use BridgeStateVersionV1.
    BridgeStateKind kind;   ///< 2: Storage mode that selects the payload interpretation.
    std::uint8_t reserved;  ///< 3: Reserved. The sender sets it to zero.
    std::uint8_t payload[]; ///< 4: UTF-8 path for ExternalFile or OpenDSPX bytes for HostState.
};

/**
 * @brief Attach request body.
 *
 * The body length is 28 plus the optional state packet length. A zero tail length means that
 * no state packet is present. The instance identifier is an opaque 128-bit value that remains
 * stable for the lifetime of the client instance.
 *
 * A control version mismatch rejects Attach. An audio ABI mismatch is reported in the attach
 * reply status and prevents audio configuration. The maxStateBytes value includes the state
 * packet header. The negotiated limit is the smaller of the server and client limits.
 * The initialKind value selects the storage mode of a new empty project. A successful restore
 * applies the storage mode from the state packet.
 */
struct AttachRequestV1 {
    std::uint8_t instanceId[16];   ///< 0: Opaque 128-bit instance identifier.
    std::uint32_t maxStateBytes;   ///< 16: Maximum state packet length, including the packet header.
    std::uint16_t protocolVersion; ///< 20: Control protocol version. Use BridgeControlVersionV1.
    std::uint16_t audioAbi;        ///< 22: Audio ABI version. Use BridgeAudioAbiV1.
    BridgeStateKind initialKind;   ///< 24: Storage mode for a newly created empty project.
    std::uint8_t editorVisible;    ///< 25: Initial project window visibility request. The value is 0 or 1.
    std::uint16_t reserved;        ///< 26: Reserved. The sender sets it to zero.
    std::uint8_t statePacket[];    ///< 28: Optional BridgeStatePacketV1 bytes.
};

/**
 * @brief Attach success reply body.
 *
 * The body length is 8 plus the byte length of one StatusEventV1 body. The status reports
 * an initial project load failure or an audio ABI mismatch if the control connection succeeded.
 */
struct AttachReplyV1 {
    std::uint32_t maxStateBytes; // 0, negotiated state packet limit
    std::uint8_t resumed; // 4
    std::uint8_t reserved[3]; // 5
    std::uint8_t status[]; // 8, one complete StatusEventV1 body
};

/**
 * @brief ConfigureAudio request body.
 *
 * One or two channels carry the project mix. An even count from four through
 * BridgeMaxAudioChannels carries one stereo pair per track in project track order.
 *
 * The request negotiates the audio sample rate, channel count, and maximum block length. The
 * body length is 16 bytes. A successful reply publishes the audio service names, the effective
 * block limit, and the current generation. A reconfiguration retires the previous audio port.
 */
struct ConfigureAudioRequestV1 {
    double sampleRate;       ///< 0: Sample rate in Hz. The value is finite and positive.
    std::uint32_t maxFrames; ///< 8: Requested maximum block length in frames. The value is nonzero.
    std::uint8_t channels;   ///< 12: Output channel count for all enabled output buses.
    std::uint8_t reserved[3]; ///< 13: Reserved. The sender sets it to zero.
};

/**
 * @brief ConfigureAudio success reply body.
 *
 * The body length is 12 plus audioNameBytes plus wakeNameBytes. Both service names have positive
 * length and are placed consecutively in names. Their lengths count UTF-8 bytes.
 */
struct ConfigureAudioReplyV1 {
    std::uint32_t generation; // 0
    std::uint32_t maxFrames; // 4, effective block limit
    std::uint16_t audioNameBytes; // 8
    std::uint16_t wakeNameBytes; // 10
    std::uint8_t names[]; // 12, audio service name followed by wake service name
};

/**
 * @brief Transport request body.
 *
 * The request reports the host transport state and optionally issues a local transport
 * command. The body length is 16 bytes. A None command only reports host state.
 *
 * The projectFrame value uses the negotiated sample rate. The hasPosition value is 0 or 1.
 * When hasPosition is zero, projectFrame is zero. Seek requires hasPosition to be 1 and a
 * negotiated sample rate. A local command is rejected with
 * ControlErrorCode::TransportOwnedByHost during host playback or offline rendering.
 */
struct TransportRequestV1 {
    std::int64_t projectFrame;         ///< 0: Project sample position. Signed and in negotiated samples.
    HostTransportState hostState;      ///< 8: Host transport state.
    LocalTransportCommand command;     ///< 9: Local transport command or None.
    std::uint8_t hasPosition;          ///< 10: Boolean value that indicates a valid projectFrame.
    std::uint8_t reserved[5];          ///< 11: Reserved. The sender sets it to zero.
};

/**
 * @brief The 4-byte success reply body for BeginOffline and EndOffline.
 *
 * Use BridgeNoAudioGeneration if the server has no published audio generation.
 */
struct AudioGenerationReplyV1 {
    std::uint32_t generation; // 0
};

/**
 * @brief SetEditorVisible request body.
 *
 * The body length is 1 byte.
 */
struct SetEditorVisibleRequestV1 {
    std::uint8_t visible; ///< 0: Requested project window visibility. The value is 0 or 1.
};

/** The complete bridge state packet returned by a successful SaveState. */
using SaveStateReplyV1 = BridgeStatePacketV1;

/**
 * @brief RestoreState request body.
 *
 * The body uses the BridgeStatePacketV1 layout. The body length equals the complete state
 * packet length and is at least 4 bytes.
 */
using RestoreStateRequestV1 = BridgeStatePacketV1;

/**
 * A project operation that can remain pending during file selection and confirmation in DiffScope.
 * A successful reply contains the state packet for the resulting project.
 */
struct ProjectActionRequestV1 {
    ProjectAction action; ///< 0: Requested operation.
};

/** The complete state packet after a successful project operation. */
using ProjectActionReplyV1 = BridgeStatePacketV1;

/**
 * @brief Status event body and the status embedded in AttachReplyV1.
 *
 * The body length is 16 plus externalPathBytes plus detailBytes. The external path is empty if
 * the project has no associated file. The diagnostic text is optional. None indicates no error.
 * Use BridgeNoAudioGeneration if the server has no published audio generation.
 */
struct StatusEventV1 {
    std::uint32_t generation; // 0
    ControlErrorCode lastError; // 4
    ProjectLoadState projectState; // 6
    AudioPortState audioState; // 7
    BridgeStateKind storageKind; // 8
    std::uint8_t windowVisible; // 9
    std::uint16_t externalPathBytes; // 10
    std::uint16_t detailBytes; // 12
    std::uint16_t reserved; // 14
    std::uint8_t text[]; // 16, external path followed by diagnostic detail
};

/**
 * @brief Common control error reply body.
 *
 * The body length is 4 plus detailBytes. The error code is nonzero. The diagnostic text is optional.
 */
struct ControlErrorReplyV1 {
    ControlErrorCode code; // 0, nonzero
    std::uint16_t detailBytes; // 2
    std::uint8_t detail[]; // 4, diagnostic detail
};

/**
 * @brief Audio request payload transported by an iceoryx2 request.
 *
 * The request is 24 bytes with 8-byte alignment. The sequence value increases within the
 * instance and associates the reply with the request. The generation value must equal the
 * current published generation. The reply header echoes the request.
 *
 * During host playback and offline rendering, projectFrame is the nonnegative host timeline
 * position at the negotiated sample rate. The client handles negative positions and segments
 * that cross zero before submitting a request. During realtime preview with the host transport
 * stopped, projectFrame is zero and the server renders from its preview cursor.
 *
 * The request carries a nonzero frame count. The server rejects invalid requests and reports
 * NotReady while offline preparation is in progress.
 */
struct alignas(8) AudioRequestV1 {
    static constexpr char IOX2_TYPE_NAME[] = "DiffScopeBridgeAudioRequestV1";

    std::uint64_t sequence;    ///< 0: Request sequence number, increasing within the instance.
    std::int64_t projectFrame; ///< 8: Host timeline position in samples, zero during realtime preview.
    std::uint32_t generation;  ///< 16: Audio generation that the request targets.
    std::uint32_t frames;      ///< 20: Requested frame count. The value is nonzero.
};

/** The result of a shared-memory audio request. */
enum class AudioReplyStatus : std::uint32_t {
    Ok = 0,
    NotReady = 1,
    InvalidRequest = 2,
    ReadFailed = 3,
    Cancelled = 4,
};

/**
 * @brief User header of an iceoryx2 audio response.
 *
 * The header is 32 bytes with 8-byte alignment. A successful response carries request.frames
 * times the negotiated channel count samples. An error response carries an empty slice.
 */
struct alignas(8) AudioReplyHeaderV1 {
    static constexpr char IOX2_TYPE_NAME[] = "DiffScopeBridgeAudioReplyHeaderV1";

    AudioRequestV1 request;  // 0, echoed request
    AudioReplyStatus status; // 24
    std::uint32_t reserved;  // 28
};

/**
 * @brief IEEE 754 binary32 element of the iceoryx2 audio reply payload.
 *
 * Samples are planar. The index of a sample is channel * request.frames + frame.
 * The response payload uses the iceoryx2 f32 slice type.
 */
using AudioSampleV1 = float;

/** The fixed prefix length of a control frame. */
inline constexpr std::size_t ControlFrameHeaderBytesV1 = offsetof(ControlFrameV1, body);
/** The fixed prefix length of a bridge state packet. */
inline constexpr std::size_t BridgeStatePacketHeaderBytesV1 = offsetof(BridgeStatePacketV1, payload);

static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);
static_assert(ControlFrameHeaderBytesV1 == 16 && offsetof(ControlFrameV1, requestId) == 8);
static_assert(BridgeStatePacketHeaderBytesV1 == 4 && offsetof(BridgeStatePacketV1, kind) == 2);
static_assert(offsetof(AttachRequestV1, statePacket) == 28);
static_assert(offsetof(AttachReplyV1, status) == 8);
static_assert(sizeof(ConfigureAudioRequestV1) == 16 && offsetof(ConfigureAudioRequestV1, maxFrames) == 8);
static_assert(offsetof(ConfigureAudioReplyV1, names) == 12);
static_assert(sizeof(TransportRequestV1) == 16 && offsetof(TransportRequestV1, hostState) == 8);
static_assert(sizeof(AudioGenerationReplyV1) == 4);
static_assert(sizeof(SetEditorVisibleRequestV1) == 1);
static_assert(sizeof(ProjectActionRequestV1) == 1);
static_assert(offsetof(StatusEventV1, text) == 16 && offsetof(StatusEventV1, detailBytes) == 12);
static_assert(offsetof(ControlErrorReplyV1, detail) == 4);
static_assert(std::is_trivial_v<AudioRequestV1> && std::is_standard_layout_v<AudioRequestV1>);
static_assert(sizeof(AudioRequestV1) == 24 && alignof(AudioRequestV1) == 8);
static_assert(std::is_trivial_v<AudioReplyHeaderV1> && std::is_standard_layout_v<AudioReplyHeaderV1>);
static_assert(sizeof(AudioReplyHeaderV1) == 32 && alignof(AudioReplyHeaderV1) == 8);
static_assert(offsetof(AudioReplyHeaderV1, status) == 24);
static_assert(sizeof(AudioSampleV1) == 4 && std::numeric_limits<AudioSampleV1>::is_iec559);

#endif
