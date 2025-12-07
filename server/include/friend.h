#ifndef FRIEND_H
#define FRIEND_H

#define FRIEND_FILE "friend.txt"
#define ACCOUNT_FILE "account.txt"

typedef struct Friend {
    char username[32];
} Friend;

// Lấy username từ user_id
int get_username_from_id(int user_id, char *username);

// Lấy danh sách bạn bè của user_id
int get_friends(int user_id, Friend *friends, int max_size);

int get_next_message_id();

// Gửi tin nhắn
int send_message(int from_id, int to_id, const char *content, const char *type);

// Kiểm tra hai user có phải bạn bè không
int are_friends(int user_id1, int user_id2);

// Gửi yêu cầu kết bạn
int send_friend_request(int from_id, int to_id);

// Chấp nhận yêu cầu kết bạn
int accept_friend_request(int msg_id, int user_id);

// Kiểm tra xem đã có friend request pending chưa
int has_pending_request(int from_id, int to_id);

// Lấy số thứ tự bạn bè mới nhất
int get_next_friend_stt();

// Thêm bạn bè vào friend.txt
int add_to_friend_list(int user_id1, int user_id2);
#endif // FRIEND_H
