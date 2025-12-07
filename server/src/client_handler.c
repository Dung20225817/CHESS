#include "client_handler.h"
#include "room.h"
#include "board.h"
#include "utils.h"
#include "server.h"
#include "auth.h"
#include "friend.h" // chứa get_friends, make_friend, struct Friend
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned __stdcall client_thread(void *arg)
{
    SOCKET client = *(SOCKET *)arg;
    free(arg);

    char buf[BUF_SIZE];

    int n = recv(client, buf, BUF_SIZE - 1, 0);
    if (n <= 0)
    {
        closesocket(client);
        return 0;
    }

    buf[n] = '\0';
    printf("[Server] Received: %s\n", buf);

    // 🔹 Kiểm tra nếu là LOGIN hoặc REGISTER message
    if (strstr(buf, "\"type\""))
    {
        char username[64] = {0}, password[64] = {0};
        char *type = strstr(buf, "\"type\"");
        char *u = strstr(buf, "\"username\"");
        char *p = strstr(buf, "\"password\"");

        if (u && p)
        {
            sscanf(u, "\"username\"%*[^'\"]\"%63[^\"]", username);
            sscanf(p, "\"password\"%*[^'\"]\"%63[^\"]", password);
        }

        // Xử lý LOGIN
        if (strstr(type, "LOGIN"))
        {
            printf("[Server] Processing login...\n");
            char *user_id = check_login(username, password);
            if (user_id)
            {
                char ok[256];
                snprintf(ok, sizeof(ok), "{\"type\":\"LOGIN\",\"success\":true,\"user_id\":\"%s\"}\n", user_id);
                send(client, ok, (int)strlen(ok), 0);
                printf("[Server] %s (id=%s) login OK\n", username, user_id);
                free(user_id);
            }
            else
            {
                const char *fail = "{\"type\":\"LOGIN\",\"success\":false}\n";
                send(client, fail, strlen(fail), 0);
                printf("[Server] %s login failed\n", username);
                closesocket(client);
                return 0;
            }
        }
        // Xử lý REGISTER
        else if (strstr(type, "REGISTER"))
        {
            printf("[Server] Processing register...\n");
            char *user_id = register_user(username, password);
            if (user_id)
            {
                char ok[256];
                snprintf(ok, sizeof(ok), "{\"type\":\"REGISTER\",\"success\":true,\"user_id\":\"%s\"}\n", user_id);
                send(client, ok, (int)strlen(ok), 0);
                printf("[Server] %s (id=%s) register OK\n", username, user_id);
                free(user_id);
            }
            else
            {
                const char *fail = "{\"type\":\"REGISTER\",\"success\":false}\n";
                send(client, fail, strlen(fail), 0);
                printf("[Server] %s register failed\n", username);
                closesocket(client);
                return 0;
            }
        }
    }

    // 🔹 Xử lý GET_FRIENDS
    if (strstr(buf, "\"type\": \"GET_FRIENDS\""))
    {
        int user_id = 0;

        // Trích xuất user_id từ JSON
        char *p = strstr(buf, "\"user_id\"");
        if (p)
        {
            char user_id_str[16] = {0};
            sscanf(p, "\"user_id\"%*[^'\"]\"%15[^\"]", user_id_str);
            user_id = atoi(user_id_str);
        }

        if (user_id > 0)
        {
            Friend friends[100];
            int n = get_friends(user_id, friends, 100);

            char response[4096];
            int offset = snprintf(response, sizeof(response), "{\"type\":\"GET_FRIENDS\",\"friends\":[");
            for (int i = 0; i < n; i++)
            {
                if (i > 0)
                    offset += snprintf(response + offset, sizeof(response) - offset, ",");
                offset += snprintf(response + offset, sizeof(response) - offset, "{\"username\":\"%s\"}", friends[i].username);
            }
            snprintf(response + offset, sizeof(response) - offset, "]}");

            send(client, response, (int)strlen(response), 0);
            printf("[Server] Sent friends list for user_id=%d\n", user_id);
        }
        else
        {
            const char *fail = "{\"type\":\"GET_FRIENDS\",\"friends\":[]}";
            send(client, fail, strlen(fail), 0);
        }

        closesocket(client);
        return 0;
    }

    // Thêm vào client_handler.c, sau phần GET_FRIENDS

    // 🔹 Xử lý SEND_MESSAGE
    if (strstr(buf, "\"type\": \"SEND_MESSAGE\"") || strstr(buf, "\"type\":\"SEND_MESSAGE\""))
    {
        int from_user_id = 0, to_user_id = 0;
        char message[256] = {0};
        char message_type[32] = "text";

        // Trích xuất dữ liệu từ JSON
        char *p_from = strstr(buf, "\"from_user_id\"");
        char *p_to = strstr(buf, "\"to_user_id\"");
        char *p_msg = strstr(buf, "\"message\"");
        char *p_type = strstr(buf, "\"message_type\"");

        if (p_from && p_to && p_msg)
        {
            char from_id_str[16] = {0};
            char to_id_str[16] = {0};

            sscanf(p_from, "\"from_user_id\"%*[^'\"]\"%15[^\"]", from_id_str);
            sscanf(p_to, "\"to_user_id\"%*[^'\"]\"%15[^\"]", to_id_str);
            sscanf(p_msg, "\"message\"%*[^'\"]\"%255[^\"]", message);

            if (p_type)
            {
                sscanf(p_type, "\"message_type\"%*[^'\"]\"%31[^\"]", message_type);
            }

            from_user_id = atoi(from_id_str);
            to_user_id = atoi(to_id_str);
        }

        if (from_user_id > 0 && to_user_id > 0 && strlen(message) > 0)
        {
            printf("[Server] SEND_MESSAGE: %d -> %d: %s (type: %s)\n",
                   from_user_id, to_user_id, message, message_type);

            // Gọi hàm send_message từ friend.c
            int msg_id = send_message(from_user_id, to_user_id, message, message_type);

            char response[512];
            if (msg_id > 0)
            {
                // Thành công - lấy timestamp hiện tại
                long timestamp = time(NULL);

                snprintf(response, sizeof(response),
                         "{\"type\":\"SEND_MESSAGE\",\"success\":true,\"msg_id\":%d,\"timestamp\":%ld,\"message\":\"Message sent\"}\n",
                         msg_id, timestamp);
            }
            else
            {
                snprintf(response, sizeof(response),
                         "{\"type\":\"SEND_MESSAGE\",\"success\":false,\"message\":\"Failed to send message\"}\n");
            }

            send(client, response, (int)strlen(response), 0);
            printf("[Server] SEND_MESSAGE response sent\n");
        }
        else
        {
            const char *fail = "{\"type\":\"SEND_MESSAGE\",\"success\":false,\"message\":\"Invalid parameters\"}\n";
            send(client, fail, strlen(fail), 0);
        }

        closesocket(client);
        return 0;
    }

    // 🔹 Xử lý ADD_FRIEND (Chấp nhận lời mời và thêm vào friend.txt)
    if (strstr(buf, "\"type\": \"ADD_FRIEND\"") || strstr(buf, "\"type\":\"ADD_FRIEND\""))
    {
        int user_id = 0, friend_id = 0;
        
        // Trích xuất user_id và friend_id từ JSON
        char *p_user = strstr(buf, "\"user_id\"");
        char *p_friend = strstr(buf, "\"friend_id\"");
        
        if (p_user && p_friend)
        {
            char user_id_str[16] = {0};
            char friend_id_str[16] = {0};
            
            sscanf(p_user, "\"user_id\"%*[^'\"]\"%15[^\"]", user_id_str);
            sscanf(p_friend, "\"friend_id\"%*[^'\"]\"%15[^\"]", friend_id_str);
            
            user_id = atoi(user_id_str);
            friend_id = atoi(friend_id_str);
        }
        
        if (user_id > 0 && friend_id > 0)
        {
            printf("[Server] ADD_FRIEND: User %d accepting request from %d\n", 
                user_id, friend_id);
            
            // Kiểm tra đã là bạn chưa
            if (are_friends(user_id, friend_id))
            {
                char response[256];
                snprintf(response, sizeof(response),
                        "{\"type\":\"ADD_FRIEND\",\"success\":false,\"message\":\"Already friends\"}\n");
                send(client, response, (int)strlen(response), 0);
                printf("[Server] Already friends\n");
            }
            else
            {
                // Thêm vào friend.txt
                int result = add_to_friend_list(user_id, friend_id);
                
                char response[256];
                if (result)
                {
                    snprintf(response, sizeof(response),
                            "{\"type\":\"ADD_FRIEND\",\"success\":true,\"message\":\"Friend added successfully\"}\n");
                    printf("[Server] ✅ Added friendship: %d <-> %d\n", user_id, friend_id);
                }
                else
                {
                    snprintf(response, sizeof(response),
                            "{\"type\":\"ADD_FRIEND\",\"success\":false,\"message\":\"Failed to add friend\"}\n");
                    printf("[Server] ❌ Failed to add friendship\n");
                }
                
                send(client, response, (int)strlen(response), 0);
            }
        }
        else
        {
            const char *fail = "{\"type\":\"ADD_FRIEND\",\"success\":false,\"message\":\"Invalid user_id or friend_id\"}\n";
            send(client, fail, strlen(fail), 0);
        }
        
        closesocket(client);
        return 0;
    }


    // 🔹 phần cũ: xử lý room, move...
    char room_name[32] = {0};

    printf("[DEBUG] Checking join: %s\n", buf);

    // Xử lý JSON message từ Bridge
    if (strstr(buf, "\"type\":\"join\"") || strstr(buf, "\"type\": \"join\""))
    {
        char *room = strstr(buf, "\"room\"");
        if (room)
        {
            sscanf(room, "\"room\"%*[^'\"]\"%31[^\"]", room_name);
            printf("[Server] Join room request: %s\n", room_name);
        }
        else
        {
            printf("[Server] Room field not found in JSON!\n");
        }
    }

    if (!room_name[0])
    {
        closesocket(client);
        return 0;
    }

    int room_idx = get_or_create_room(room_name);
    if (room_idx == -1)
    {
        closesocket(client);
        return 0;
    }

    Room *room = &rooms[room_idx];
    char player_color = assign_player(room, client);
    // Gửi màu quân cho player
    printf("[Server] Player assigned color: %s\n", (player_color == 'w') ? "white" : "black");
    // Sau đó gửi trạng thái bàn cờ
    send_initial_state(client, room, player_color);

    while ((n = recv(client, buf, BUF_SIZE - 1, 0)) > 0)
    {
        buf[n] = '\0';
        printf("[Server] Move received: %s\n", buf);

        char from[3] = {0}, to[3] = {0};
        char *p = strstr(buf, "\"move\":\"");
        if (!p)
            continue;
        p += 8;
        strncpy(from, p, 2);
        strncpy(to, p + 2, 2);

        EnterCriticalSection(&cs);
        promotion_move(room, from, to);

        char result = check_game_over(room);
        if (result)
        {
            char msg[128];
            if (result == 'w')
                sprintf(msg, "{\"type\":\"gameOver\",\"winner\":\"white\",\"reason\":\"checkmate\"}");
            else if (result == 'b')
                sprintf(msg, "{\"type\":\"gameOver\",\"winner\":\"black\", \"reason\":\"checkmate\"}");
            else
                sprintf(msg, "{\"type\":\"gameOver\",\"winner\":\"draw\"}");

            broadcast_room(room, msg);
            init_board(room->board, &room->turn);
        }
        else
        {
            char json[4096];
            get_board_json(room, json);
            broadcast_room(room, json);
        }
        LeaveCriticalSection(&cs);
    }

    remove_player(room, client);
    closesocket(client);
    return 0;
}
