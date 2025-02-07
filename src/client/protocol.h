enum class RequestCode {
    Register = 600,
    UsersList = 601,
    GetUserPublicKey = 602,
    SendMessage = 603,
    GetPendingMessages = 604
};

enum class ResponseCode {
    RegistrationSuccess = 2100,
    UsersList = 2101,
    PublicKey = 2102,
    MessageSent = 2103,
    PendingMessages = 2104,
    GeneralError = 9000
};

enum class RequestHeaderFields {
    UserId = 16,
    Version = 1,
    Code = 1,
    PayloadSize = 2
};

enum class RegisterPayloadFields {
    NameLen = 255,
    PublicKey = 160
};

enum class UserPublicKeyPayloadFields {
    UserId = 16,
};

enum class SendMessagePayloadFields {
    UserId = 16,
    MessageType = 1,
    ContentSize = 4
};