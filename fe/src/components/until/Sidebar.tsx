import React, { useState, useEffect } from "react";
import "../until/Sidebar.css";
import { getFriendsWS } from "../context/friendWS";

type SidebarProps = {
  user: any;
  onClose: () => void;
  globalWS?: WebSocket | null; // WebSocket connection từ parent
};

type FriendRequest = {
  msg_id: number;
  from_user_id: string;
  message: string;
  timestamp: number;
};

export default function Sidebar({ user, onClose, globalWS }: SidebarProps) {
  const [friends, setFriends] = useState<string[]>([]);
  const [loading, setLoading] = useState(false);
  const [showRequestModal, setShowRequestModal] = useState(false);
  const [friendRequests, setFriendRequests] = useState<FriendRequest[]>([]);
  const [showNotificationModal, setShowNotificationModal] = useState(false);

  const [requestForm, setRequestForm] = useState({
    toUserId: "",
    message: ""
  });

  // Lắng nghe notifications từ WebSocket
  useEffect(() => {
    if (!globalWS) return;

    const handleMessage = (event: MessageEvent) => {
      try {
        const data = JSON.parse(event.data);

        // Nhận notification friend request
        if (data.type === "MESSAGE_NOTIFICATION" && data.message_type === "friend_request") {
          console.log("🔔 New friend request received:", data);

          setFriendRequests(prev => [...prev, {
            msg_id: data.msg_id,
            from_user_id: data.from_user_id,
            message: data.message,
            timestamp: data.timestamp
          }]);
        }
      } catch (error) {
        console.error("Error parsing message:", error);
      }
    };

    globalWS.addEventListener("message", handleMessage);

    return () => {
      globalWS.removeEventListener("message", handleMessage);
    };
  }, [globalWS]);

  const fetchFriends = async () => {
    if (!user?.user_id) return;
    setLoading(true);
    const list = await getFriendsWS(user.user_id);
    setFriends(list);
    setLoading(false);
  };

  const handleSendFriendRequest = async () => {
    if (!requestForm.toUserId || !requestForm.message || !globalWS) {
      alert("Vui lòng điền đầy đủ thông tin");
      return;
    }

    const message = {
      type: "SEND_MESSAGE",
      from_user_id: user.user_id,
      to_user_id: requestForm.toUserId,
      message: requestForm.message,
      message_type: "friend_request"
    };

    console.log("📤 Sending friend request:", message);

    // Gửi qua WebSocket
    globalWS.send(JSON.stringify(message));

    // Đợi response
    const responseHandler = (event: MessageEvent) => {
      try {
        const data = JSON.parse(event.data);
        if (data.type === "SEND_MESSAGE") {
          globalWS.removeEventListener("message", responseHandler);

          if (data.success) {
            alert("✅ Đã gửi lời mời kết bạn!");
            setRequestForm({ toUserId: "", message: "" });
            setShowRequestModal(false);
          } else {
            alert("❌ Gửi lời mời thất bại: " + data.message);
          }
        }
      } catch (error) {
        console.error("Error:", error);
      }
    };

    globalWS.addEventListener("message", responseHandler);

    // Timeout sau 5 giây
    setTimeout(() => {
      globalWS.removeEventListener("message", responseHandler);
    }, 5000);
  };

  const handleAcceptRequest = async (request: FriendRequest) => {
    if (!globalWS) return;

    const message = {
      type: "ADD_FRIEND",
      user_id: user.user_id,
      friend_id: request.from_user_id
    };

    console.log("✅ Accepting friend request:", message);

    globalWS.send(JSON.stringify(message));

    // Đợi response
    const responseHandler = (event: MessageEvent) => {
      try {
        const data = JSON.parse(event.data);
        if (data.type === "ADD_FRIEND") {
          globalWS.removeEventListener("message", responseHandler);

          if (data.success) {
            alert("✅ Đã chấp nhận lời mời!");
            // Xóa request khỏi danh sách
            setFriendRequests(prev =>
              prev.filter(r => r.msg_id !== request.msg_id)
            );
            // Refresh danh sách bạn bè
            fetchFriends();
          } else {
            alert("❌ Chấp nhận thất bại: " + data.message);
          }
        }
      } catch (error) {
        console.error("Error:", error);
      }
    };

    globalWS.addEventListener("message", responseHandler);

    setTimeout(() => {
      globalWS.removeEventListener("message", responseHandler);
    }, 5000);
  };

  const handleRejectRequest = (request: FriendRequest) => {
    // Xóa khỏi danh sách local
    setFriendRequests(prev =>
      prev.filter(r => r.msg_id !== request.msg_id)
    );
    alert("❌ Đã từ chối lời mời");
  };

  return (
    <div className="sidebar-overlay" onClick={onClose}>
      <div className="sidebar" onClick={(e) => e.stopPropagation()}>
        <h3 className="sidebar-title">Thông Tin Người Dùng</h3>

        <div className="sidebar-user">
          <div className="avatar-large">👤</div>
          <div className="sidebar-username">{user?.username || "Guest"}</div>
          <div className="sidebar-id">ID: {user?.user_id || "N/A"}</div>
        </div>

        <hr />

        {/* Tiêu đề + các nút action */}
        <div className="friend-header">
          <h4 className="sidebar-section-title">Danh sách bạn bè</h4>

          <div className="header-actions">
            {/* Nút thông báo friend request */}
            <button
              className="notification-btn"
              onClick={() => setShowNotificationModal(true)}
              title="Lời mời kết bạn"
            >
              <span className="bell-icon">🔔</span>
              {friendRequests.length > 0 && (
                <span className="notification-badge">{friendRequests.length}</span>
              )}
            </button>

            {/* Nút gửi lời mời kết bạn */}
            <button
              className="add-friend-btn"
              onClick={() => setShowRequestModal(true)}
              title="Gửi lời mời kết bạn"
            >
              <span className="plus-icon">➕</span>
            </button>

            {/* Nút reload */}
            <button
              className="reload-icon-btn"
              onClick={fetchFriends}
              title="Làm mới"
            >
              <span className={`reload-icon ${loading ? "spin" : ""}`}>⟳</span>
            </button>
          </div>
        </div>

        {/* Danh sách bạn bè */}
        <ul className="friend-list scrollable">
          {loading && <li>Đang tải...</li>}

          {!loading && friends.length === 0 && (
            <li>Không có bạn nào</li>
          )}

          {!loading &&
            friends.map((f, i) => <li key={i}>{f}</li>)}
        </ul>

        {/* Modal gửi lời mời kết bạn */}
        {showRequestModal && (
          <div className="modal-overlay" onClick={() => setShowRequestModal(false)}>
            <div className="modal-content" onClick={(e) => e.stopPropagation()}>
              <h3 className="modal-title">📩 Gửi Lời Mời Kết Bạn</h3>

              <div className="form-group">
                <label htmlFor="to-user-id">ID Người Nhận</label>
                <input
                  id="to-user-id"
                  type="text"
                  placeholder="Nhập ID người dùng..."
                  value={requestForm.toUserId}
                  onChange={(e) => setRequestForm({
                    ...requestForm,
                    toUserId: e.target.value
                  })}
                  className="modal-input"
                />
              </div>

              <div className="form-group">
                <label htmlFor="message">Lời nhắn</label>
                <textarea
                  id="message"
                  placeholder="Nhập lời nhắn (ví dụ: Hãy kết bạn với tôi!)..."
                  value={requestForm.message}
                  onChange={(e) => setRequestForm({
                    ...requestForm,
                    message: e.target.value
                  })}
                  className="modal-textarea"
                  rows={3}
                />
              </div>

              <div className="modal-actions">
                <button
                  className="modal-btn cancel-btn"
                  onClick={() => {
                    setRequestForm({ toUserId: "", message: "" });
                    setShowRequestModal(false);
                  }}
                >
                  Hủy
                </button>
                <button
                  className="modal-btn confirm-btn"
                  onClick={handleSendFriendRequest}
                  disabled={!requestForm.toUserId || !requestForm.message}
                >
                  Gửi
                </button>
              </div>
            </div>
          </div>
        )}

        {/* Modal thông báo friend requests */}
        {showNotificationModal && (
          <div className="modal-overlay" onClick={() => setShowNotificationModal(false)}>
            <div className="modal-content notification-modal" onClick={(e) => e.stopPropagation()}>
              <h3 className="modal-title">🔔 Lời Mời Kết Bạn</h3>

              <div className="notification-list">
                {friendRequests.length === 0 ? (
                  <p className="no-notifications">Không có lời mời nào</p>
                ) : (
                  friendRequests.map((request) => (
                    <div key={request.msg_id} className="notification-item">
                      <div className="notification-header">
                        <span className="from-user">👤 User {request.from_user_id}</span>
                        <span className="notification-time">
                          {new Date(request.timestamp * 1000).toLocaleTimeString()}
                        </span>
                      </div>
                      <p className="notification-message">{request.message}</p>
                      <div className="notification-actions">
                        <button
                          className="accept-btn"
                          onClick={() => handleAcceptRequest(request)}
                        >
                          ✅ Chấp nhận
                        </button>
                        <button
                          className="reject-btn"
                          onClick={() => handleRejectRequest(request)}
                        >
                          ❌ Từ chối
                        </button>
                      </div>
                    </div>
                  ))
                )}
              </div>

              <div className="modal-actions">
                <button
                  className="modal-btn cancel-btn"
                  onClick={() => setShowNotificationModal(false)}
                >
                  Đóng
                </button>
              </div>
            </div>
          </div>
        )}
      </div>
    </div>
  );
}