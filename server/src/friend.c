#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FRIEND_FILE "friend.txt"
#define ACCOUNT_FILE "accounts.txt"
#define MESSAGE_FILE "messages.txt"
#define FRIEND_REQUEST_FILE "friend_requests.txt"

typedef struct Friend {
    char username[32];
} Friend;

typedef struct Message {
    int id;
    int from_id;
    int to_id;
    char content[256];
    char type[32];  // "text", "friend_request"
    char status[32]; // "pending", "accepted", "rejected"
    long timestamp;
} Message;

// Lấy username từ user_id
int get_username_from_id(int user_id, char *username) {
    FILE *fp = fopen(ACCOUNT_FILE, "r");
    printf("Opening account.txt to find username for user_id=%d\n", user_id);
    if (!fp) return 0;
    printf("Opened account.txt successfully\n");
    
    int id;
    char name[32], pass[32];
    while (fscanf(fp, "%d %31s %31s", &id, name, pass) == 3) {
        if (id == user_id) {
            printf("Found username: %s for user_id=%d\n", name, user_id);
            strncpy(username, name, 32);
            username[31] = '\0';
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}


// Lấy message ID mới nhất
int get_next_message_id() {
    FILE *fp = fopen(MESSAGE_FILE, "r");
    if (!fp) return 1;
    
    int max_id = 0, id;
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%d", &id) == 1) {
            if (id > max_id) max_id = id;
        }
    }
    
    fclose(fp);
    return max_id + 1;
}

// Gửi tin nhắn
// Trả về: message_id nếu thành công, -1 nếu thất bại
int send_message(int from_id, int to_id, const char *content, const char *type) {
    if (!content || strlen(content) == 0) {
        printf("[ERROR] Message content is empty\n");
        return -1;
    }
    
    // Kiểm tra user tồn tại
    char from_username[32], to_username[32];
    if (!get_username_from_id(from_id, from_username)) {
        printf("[ERROR] from_id=%d not found\n", from_id);
        return -1;
    }
    if (!get_username_from_id(to_id, to_username)) {
        printf("[ERROR] to_id=%d not found\n", to_id);
        return -1;
    }
    
    FILE *fp = fopen(MESSAGE_FILE, "a");
    if (!fp) {
        printf("[ERROR] Cannot open messages.txt\n");
        return -1;
    }
    
    int msg_id = get_next_message_id();
    long timestamp = time(NULL);
    const char *msg_type = (type && strlen(type) > 0) ? type : "text";
    
    // Format: msg_id from_id to_id type status timestamp content
    fprintf(fp, "%d %d %d %s pending %ld %s\n", 
            msg_id, from_id, to_id, msg_type, timestamp, content);
    
    fclose(fp);
    
    printf("[SUCCESS] Message sent: id=%d, from=%s(%d), to=%s(%d), type=%s\n",
           msg_id, from_username, from_id, to_username, to_id, msg_type);
    
    return msg_id;
}

// Kiểm tra xem 2 user đã là bạn bè chưa
int are_friends(int user_id1, int user_id2) {
    FILE *fp = fopen(FRIEND_FILE, "r");
    if (!fp) return 0;
    
    int stt, a_id, b_id;
    while (fscanf(fp, "%d %d %d", &stt, &a_id, &b_id) == 3) {
        if ((a_id == user_id1 && b_id == user_id2) ||
            (a_id == user_id2 && b_id == user_id1)) {
            fclose(fp);
            return 1;
        }
    }
    
    fclose(fp);
    return 0;
}

// Kiểm tra xem đã có friend request pending chưa
int has_pending_request(int from_id, int to_id) {
    FILE *fp = fopen(MESSAGE_FILE, "r");
    if (!fp) return 0;
    
    int msg_id, f_id, t_id;
    char type[32], status[32], content[256];
    long timestamp;
    
    while (fscanf(fp, "%d %d %d %31s %31s %ld %255[^\n]", 
                  &msg_id, &f_id, &t_id, type, status, &timestamp, content) == 7) {
        if (strcmp(type, "friend_request") == 0 &&
            strcmp(status, "pending") == 0 &&
            f_id == from_id && t_id == to_id) {
            fclose(fp);
            return 1;
        }
    }
    
    fclose(fp);
    return 0;
}

// Lấy số thứ tự bạn bè mới nhất
int get_next_friend_stt() {
    FILE *fp = fopen(FRIEND_FILE, "r");
    if (!fp) return 1;
    
    int max_stt = 0, stt;
    char line[128];
    while (fgets(line, sizeof(line), fp)) {
        if (sscanf(line, "%d", &stt) == 1) {
            if (stt > max_stt) max_stt = stt;
        }
    }
    
    fclose(fp);
    return max_stt + 1;
}

// Thêm bạn bè vào friend.txt
int add_to_friend_list(int user_id1, int user_id2) {
    FILE *fp = fopen(FRIEND_FILE, "a");
    if (!fp) {
        printf("[ERROR] Cannot open friend.txt\n");
        return 0;
    }
    
    int stt = get_next_friend_stt();
    fprintf(fp, "%d %d %d\n", stt, user_id1, user_id2);
    fclose(fp);
    
    printf("[SUCCESS] Added friendship: stt=%d, user1=%d, user2=%d\n", 
           stt, user_id1, user_id2);
    return 1;
}

// Gửi yêu cầu kết bạn
// Trả về: message_id nếu thành công, -1 nếu thất bại
int send_friend_request(int from_id, int to_id) {
    char from_username[32], to_username[32];
    
    if (!get_username_from_id(from_id, from_username)) {
        printf("[ERROR] from_id=%d not found\n", from_id);
        return -1;
    }
    
    if (!get_username_from_id(to_id, to_username)) {
        printf("[ERROR] to_id=%d not found\n", to_id);
        return -1;
    }
    
    // Kiểm tra đã là bạn chưa
    if (are_friends(from_id, to_id)) {
        printf("[ERROR] Users %d and %d are already friends\n", from_id, to_id);
        return -2;
    }
    
    // Kiểm tra đã gửi request chưa
    if (has_pending_request(from_id, to_id)) {
        printf("[ERROR] Friend request already sent from %d to %d\n", from_id, to_id);
        return -3;
    }
    
    // Tạo nội dung tin nhắn
    char content[256];
    snprintf(content, sizeof(content), 
             "%s wants to be your friend", from_username);
    
    // Gửi tin nhắn với type = "friend_request"
    int msg_id = send_message(from_id, to_id, content, "friend_request");
    
    if (msg_id > 0) {
        printf("[SUCCESS] Friend request sent: %s(%d) -> %s(%d)\n",
               from_username, from_id, to_username, to_id);
    }
    
    return msg_id;
}

// Chấp nhận lời mời kết bạn
int accept_friend_request(int msg_id, int user_id) {
    // Đọc toàn bộ messages.txt vào bộ nhớ
    FILE *fp = fopen(MESSAGE_FILE, "r");
    if (!fp) {
        printf("[ERROR] Cannot open messages.txt\n");
        return 0;
    }
    
    Message messages[1000];
    int count = 0;
    int found = 0;
    int from_id = -1, to_id = -1;
    
    while (count < 1000 && 
           fscanf(fp, "%d %d %d %31s %31s %ld %255[^\n]",
                  &messages[count].id,
                  &messages[count].from_id,
                  &messages[count].to_id,
                  messages[count].type,
                  messages[count].status,
                  &messages[count].timestamp,
                  messages[count].content) == 7) {
        
        if (messages[count].id == msg_id) {
            if (messages[count].to_id != user_id) {
                printf("[ERROR] User %d is not the recipient of message %d\n", 
                       user_id, msg_id);
                fclose(fp);
                return 0;
            }
            
            if (strcmp(messages[count].type, "friend_request") != 0) {
                printf("[ERROR] Message %d is not a friend request\n", msg_id);
                fclose(fp);
                return 0;
            }
            
            if (strcmp(messages[count].status, "pending") != 0) {
                printf("[ERROR] Friend request %d is not pending\n", msg_id);
                fclose(fp);
                return 0;
            }
            
            // Cập nhật status thành "accepted"
            strcpy(messages[count].status, "accepted");
            from_id = messages[count].from_id;
            to_id = messages[count].to_id;
            found = 1;
        }
        
        count++;
    }
    fclose(fp);
    
    if (!found) {
        printf("[ERROR] Message %d not found\n", msg_id);
        return 0;
    }
    
    // Ghi lại toàn bộ messages với status đã update
    fp = fopen(MESSAGE_FILE, "w");
    if (!fp) {
        printf("[ERROR] Cannot write to messages.txt\n");
        return 0;
    }
    
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d %d %d %s %s %ld %s\n",
                messages[i].id,
                messages[i].from_id,
                messages[i].to_id,
                messages[i].type,
                messages[i].status,
                messages[i].timestamp,
                messages[i].content);
    }
    fclose(fp);
    
    // Thêm vào friend.txt
    if (!add_to_friend_list(from_id, to_id)) {
        printf("[ERROR] Failed to add to friend list\n");
        return 0;
    }
    
    printf("[SUCCESS] Friend request accepted: %d and %d are now friends\n",
           from_id, to_id);
    
    return 1;
}

// Lấy danh sách bạn bè của user_id
int get_friends(int user_id, Friend *friends, int max_size) {
    FILE *fp = fopen(FRIEND_FILE, "r");
    if (!fp) {
        printf("Cannot open friend.txt\n");
        return 0;
    }
    printf("Open friend.txt success\n");

    int count = 0;
    int stt, a_id, b_id;
    while (fscanf(fp, "%d %d %d", &stt, &a_id, &b_id) == 3) {
        printf("Read line: stt=%d, a_id=%d, b_id=%d\n", stt, a_id, b_id);

        if (a_id == user_id || b_id == user_id) {
            int friend_id = (a_id == user_id) ? b_id : a_id;
            printf(" -> Found friend_id = %d\n", friend_id);

            char username[32];
            if (get_username_from_id(friend_id, username)) {
                printf(" -> Resolved username = %s\n", username);

                if (count < max_size) {
                    strncpy(friends[count].username, username, 32);
                    friends[count].username[31] = '\0';
                    count++;
                    printf(" -> Added to list (count = %d)\n", count);
                }
            } else {
                printf(" -> Cannot find username by ID %d\n", friend_id);
            }
        }
    }

    fclose(fp);
    return count;
}