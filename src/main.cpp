#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <string>
#include <iostream>


namespace
{
    uint64_t connNumber = 0;
}


int main( void )
{
    // Create a TCP socket (IPv4)
    const int serverFd = socket( AF_INET, SOCK_STREAM, 0 );
    if ( serverFd < 0 )
    {
        perror("Socket failed");

        return EXIT_FAILURE;
    }

    // Re-use port immediately after closing to avoid "Address already in use"
    constexpr int opt = 1;
    setsockopt(
        serverFd,
        SOL_SOCKET,
        SO_REUSEADDR,
        &opt,
        sizeof(opt));

    // Define the server address and port
    sockaddr_in address{};
    address.sin_family      = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port        = htons(8080);

    // Bind the socket to the address and port
    const int bindResult = bind( serverFd, (struct sockaddr*)&address, sizeof(address) );
    if ( bindResult < 0 )
    {
        perror( "Bind failed" );
        close( serverFd );

        return EXIT_FAILURE;
    }

    // Start Listening for incoming connections (backlog of 5)
    if ( listen( serverFd, 5 ) < 0 )
    {
        perror("Listen failed");
        close(serverFd);

        return EXIT_FAILURE;
    }

    std::cout << "Server listening on port 8080" << std::endl;


    while ( true )
    {
        // Accept an incoming client connection (blocking)
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof( clientAddr );
        const int clientFd  = accept( serverFd, (struct sockaddr*)&clientAddr, &clientLen );
        if ( clientFd < 0 )
        {
            perror("Accept failed");
            continue; // Skip this failed attempt and wait for the next client.
        }

        // Configure poll() to watch clientFd for incoming data (POLLIN)
        pollfd pfd{};
        pfd.fd     = clientFd;
        pfd.events = POLLIN;

        while ( true )
        {
            // Wait up to 3000 milliseconds (3 seconds for data to arrive)
            const int ready = poll( &pfd, 1, 3000 );

            if ( ready < 0 )
            {
                perror("Poll error");
                break;
            }
            else if ( ready == 0 )
            {
                // Timeout reached: no new data arrived in 3 seconds
                std::cout << "Client idle timeout. Closing connection." << std::endl;
                break;
            }
            else if ( pfd.revents & (POLLIN | POLLHUP | POLLERR) )
            {
                char buffer[4096] = {0};
                ssize_t bytesRead = read( clientFd, buffer, sizeof(buffer)-1 );
                if ( bytesRead <= 0 )
                {
                    std::cout << "Client Disconnected" << std::endl;
                    break;
                }

                ++connNumber;
                std::cout << "Received:\n" << buffer << "\n";

                // Send a valid HTTP response
                const std::string content = "Hello! Connection #" + std::to_string(connNumber) + "\r\n";
                std::string headers = "HTTP/1.1 200 OK\r\n";
                headers += "Content-Type: text/plain\r\n";
                headers += "Content-Length: ";
                headers += std::to_string(content.length());
                headers += "\r\n";
                headers += "Connection: close\r\n\r\n";
                const std::string response = headers + content;
                send( clientFd, response.c_str(), response.length(), 0 );

                // Break immediately after replying if closing the HTTP connection
                break;
            }
        }

        // Close the current client connection
        close( clientFd );
    }

    // Close the server
    close( serverFd );

    return EXIT_SUCCESS;
}
