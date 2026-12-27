namespace RenderCore.Api.Services;

// Thrown by the services and translated to HTTP status codes by the ExceptionHandlingMiddleware.

/// <summary>400: the request is not valid.</summary>
public class InvalidRequestException(string message) : Exception(message);

/// <summary>404: the requested item does not exist.</summary>
public class NotFoundException(string message) : Exception(message);

/// <summary>409: the request does not fit the current state.</summary>
public class ConflictException(string message) : Exception(message);
