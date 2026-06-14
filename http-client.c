//
//  Lab4P1.c
//  Lab4P1
//
//  Created by David Sovann on 20/9/2025.
//
/*
 HTTP Client Implementation
 A simple HTTP client that sends HEAD requests to web servers and displays response status codes and headers. Uses raw socket programming without external HTTP libraries.
 
 Usage: ./http_client <hostname>
 
 Features:
 - HTTP/1.1 compliant with required Host header
 - Extracts and displays HTTP status codes
 - Shows Content-Type and Last-Modified headers
 - Proper error handling and connection management
 
 How it works:
 1. Connects to port 80 on specified hostname
 2. Sends properly formatted HTTP HEAD request
 3. Receives and parses HTTP response
 4. Displays status code and relevant headers
 5. Closes connection
 
 Compilation: gcc -o http_client http_client.c
 */

#include <stdio.h> // Standard I/O functions
#include <stdlib.h> // Standard library functions (exit, malloc)
#include <string.h> // String manipulation functions (strlen, strstr)
#include <unistd.h> // POSIX API (close, read, write)
#include <sys/socket.h> // Socket programming interfaces
#include <netinet/in.h> // Internet address family structures
#include <netdb.h> // Network database operations
#include <arpa/inet.h> // Internet address manipulation functions

#define BUFFER_SIZE 4096 // Size of buffer for storing HTTP response data
#define HTTP_PORT 80 // Default port for HTTP protocol


/*
 - Function to create a socket and establishes a TCP connection to the server
 - Parameter:
    - hostname: Domain name or IP address of the target server
    - port: TCP port number to connect to (typically 80 for HTTP)
 - It return socket file descriptor for the established connection
 - Process:
    1. Creates a TCP socket
    2. Resolves hostname to IP address using DNS
    3. Configures server address structure
    4. Establishes connection to the server
    5. Returns the connected socket descriptor
 */
int connect_to_server(const char *hostname, int port)
{
    int sockfd; // Socket file descriptor
    struct sockaddr_in server_addr; // Server address structure
    struct hostent *server;  // Host entry structure for DNS lookup
    
    // Create a TCP socket
    // AF_INET = IPv4 address family
    // SOCK_STREAM = TCP socket type
    // 0 = default protocol (TCP)
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0)
    {
        perror("Error creating socket");
        exit(EXIT_FAILURE);
    }
    
    // Get server information
    // DNS resolution: Convert hostname to IP address
    // gethostbyname() returns a hostent structure containing IP information
    server = gethostbyname(hostname);
    if (server == NULL)
    {
        fprintf(stderr, "Error: No such host '%s'\n", hostname);
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    
    // Set up server address structure
    memset(&server_addr, 0, sizeof(server_addr)); // Zero out the structure
    server_addr.sin_family = AF_INET;  // IPv4 address family
    server_addr.sin_port = htons(port); // Convert port to network byte orde
    
    // Copy the resolved IP address from hostent structure to server_addr
    memcpy(&server_addr.sin_addr.s_addr, server->h_addr, server->h_length);
    
    // Establish TCP connection to the server
    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("Error connecting to server");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
    
    return sockfd;  // Return the connected socket descriptor
}

/*
 - Function to send HTTP HEAD request
 - It constructs and sends an HTTP HEAD request to the server
 - Parameter:
    - sockfd: Connected socket descriptor for communication
    - hostname: Target hostname for the HTTP Host header
 - Process:
    1 Formats a proper HTTP/1.1 HEAD request
    2 Includes required headers (Host, Connection)
    3 Sends the request through the socket
    4 Handles any transmission errors
 */
void send_head_request(int sockfd, const char *hostname)
{
    // Buffer to hold the HTTP request string
    char request[512];
    
    // Format the HEAD request
    // HEAD method requests only headers, no body
    // HTTP/1.1 requires Host header
    // Connection: close tells server to close connection after response
    // \r\n\r\n terminates the headers (empty line)
    snprintf(request, sizeof(request), 
             "HEAD / HTTP/1.1\r\n" // Request line: METHOD URI PROTOCOL
             "Host: %s\r\n" // Required Host header for HTTP/1.1
             "Connection: close\r\n" // Request connection closure after response
             "\r\n", // Empty line terminates headers
             hostname);   // Insert hostname into Host header
    
    // Send the formatted request through the socket
    // send() transmits data over the connected socket
    if (send(sockfd, request, strlen(request), 0) < 0)
    {
        perror("Error sending request"); // Print error if send fails
        close(sockfd); // Clean up socket
        exit(EXIT_FAILURE); // Exit program
    }
    // Display the sent request for debugging
    printf("Request sent:\n%s\n", request);
}

// Function to parse and extract headers from response
/*
 - Function to parse and extract headers from response
 - It parses the HTTP response and extracts relevant information
 - Parameter:
 -   - response: Buffer containing the complete HTTP response
 - Process:
 -   1 Parses the status line to extract HTTP response code
 -   2 Iterates through headers looking for specific fields
 -   3 Prints the status code and requested headers if available
 -   4 Stops processing at the end of headers (empty line)
 */
void parse_response(const char *response)
{
    char *line_start = (char *)response; // Pointer to start of current line
    char *line_end; // Pointer to end of current line
    int first_line = 1; // Flag to identify status line
    
    printf("Response received:\n");
    
    // Process each line until end of headers or end of buffer
    // strstr() finds the next CRLF sequence marking line end
    while ((line_end = strstr(line_start, "\r\n")) != NULL)
    {
        // Temporarily null terminate the current line for processing
        // Replace \r with null terminator
        *line_end = '\0';
        
        // Process the status line (first line)
        if (first_line)
        {
            // HTTP status line format: "HTTP/1.1 200 OK"
            char *status_code = strstr(line_start, " "); // Find first space
            if (status_code != NULL)
            {
                status_code++; // Move past the space
                char *status_msg = strstr(status_code, " "); // Find space after code
                if (status_msg != NULL)
                {
                    *status_msg = '\0'; // Terminate status code
                    status_msg++; // Move to status message
                    printf("HTTP Response Code: %s (%s)\n", status_code, status_msg);
                }
            }
            first_line = 0; // Done with status line
        }
        else if (strlen(line_start) == 0)
        {
            // Empty line indicates end of headers
            break;
        }
        else // Process header lines
        {
            // Check for Content-Type header
            if (strncasecmp(line_start, "Content-Type:", 13) == 0)
            {
                printf("Content-Type: %s\n", line_start + 13); // Print header value
            }
            // Check for Last-Modified header
            else if (strncasecmp(line_start, "Last-Modified:", 14) == 0)
            {
                printf("Last-Modified: %s\n", line_start + 14); // Print header value
            }
        }
        // Move to next line
        line_start = line_end + 2; // +2 to skip both \r and \n
    }
}

/*
 - Program entry point - coordinates the entire HTTP client workflow
 - Process:
    1 Parse command line arguments
    2 Establish TCP connection to server
    3 Send HTTP HEAD request
    4 Receive HTTP response
    5 Parse and display response information
    6 Clean up resources and exit
 */
int main(int argc, char *argv[])
{
    int sockfd; // Socket file descriptor
    char buffer[BUFFER_SIZE]; // Buffer for HTTP response
    ssize_t bytes_received; // Number of bytes received
    
    // Validate command line arguments
    // Expecting: program_name hostname
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <hostname>\n", argv[0]);
        exit(EXIT_FAILURE); // Exit if incorrect arguments
    }
    
    // Extract hostname from command line
    const char *hostname = argv[1];
    
    printf("Connecting to %s on port %d...\n", hostname, HTTP_PORT);
    
    // Establish TCP connection to the web server
    sockfd = connect_to_server(hostname, HTTP_PORT);
    
    printf("Connected successfully. Sending HEAD request...\n");
    
    // Send HTTP HEAD request to the server
    send_head_request(sockfd, hostname);
    
    // Receive HTTP response from server
    // recv() blocks until data is available or connection closes
    bytes_received = recv(sockfd, buffer, BUFFER_SIZE - 1, 0);
    if (bytes_received < 0)
    {
        perror("Error receiving response"); // Print receive error
        close(sockfd); // Clean up socket
        exit(EXIT_FAILURE);
    }
    
    // Null terminate the response
    buffer[bytes_received] = '\0';
    
    // Parse and display the response
    parse_response(buffer);
    
    // Close the socket
    close(sockfd);
    
    return 0;// Successful program execution
}
