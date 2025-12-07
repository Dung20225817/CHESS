import React, { useState, useEffect } from "react";
import { useAuth } from "../context/AuthContext";
import Sidebar from "../until/Sidebar";
import "./HomePage.css";

type HomePageProps = {
  onEnterRoom: (roomId: string) => void;
  onLogout: () => void;
};

export default function HomePage({ onEnterRoom, onLogout }: HomePageProps) {
  const { user } = useAuth(); // ✅ Lấy user từ AuthContext
  const [roomId, setRoomId] = useState("");
  const [hoveredBtn, setHoveredBtn] = useState<string | null>(null);
  const [hoveredCard, setHoveredCard] = useState<number | null>(null);
  const [showSidebar, setShowSidebar] = useState(false);
  
  // ⭐ State cho WebSocket
  const [globalWS, setGlobalWS] = useState<WebSocket | null>(null);

  // ⭐ Khởi tạo WebSocket khi user thay đổi
  useEffect(() => {
    // ❌ BỎ: Đừng lấy từ localStorage vì đã có AuthContext
    // ✅ DÙNG: user từ useAuth()
    
    if (!user?.user_id) {
      console.log("⏸️ No user, skipping WebSocket connection");
      return;
    }

    console.log("🔌 Creating WebSocket connection for user:", user.user_id);
    const ws = new WebSocket("ws://localhost:8765");

    ws.onopen = () => {
      console.log("✅ WebSocket connected");
      
      // Đăng ký user với Bridge
      ws.send(JSON.stringify({
        type: "CONNECT",
        user_id: user.user_id
      }));
    };

    ws.onmessage = (event) => {
      console.log("📥 Message received:", event.data);
      // Sidebar sẽ tự động nhận message này qua addEventListener
    };

    ws.onerror = (error) => {
      console.error("❌ WebSocket error:", error);
    };

    ws.onclose = () => {
      console.log("🔌 WebSocket closed");
    };

    setGlobalWS(ws);

    // ⭐ Cleanup khi user logout hoặc component unmount
    return () => {
      console.log("🧹 Closing WebSocket");
      ws.close();
      setGlobalWS(null);
    };
  }, [user?.user_id]); // ✅ Dependency: Khi user_id thay đổi

  return (
    <div className="home-page">
      {/* Header */}
      <header className="header">
        <div className="logo">♔ Chess Master</div>
        
        {/* User Info - Click để mở Sidebar */}
        <div 
          className="user-info" 
          onClick={() => setShowSidebar(!showSidebar)}
          style={{ cursor: 'pointer' }}
        >
          <div className="username">{user?.username || "Người chơi"}</div>
          <div className="user-id">ID: {user?.user_id || "---"}</div>
        </div>
      </header>

      {/* Stats */}
      <section className="stats">
        {[
          { icon: "🏆", value: "24", label: "Chiến Thắng" },
          { icon: "🔥", value: "67%", label: "Tỷ Lệ Thắng" },
          { icon: "📈", value: "1650", label: "Xếp Hạng" },
        ].map((stat, i) => (
          <div
            key={i}
            className="stat-card"
            onMouseEnter={() => setHoveredCard(i)}
            onMouseLeave={() => setHoveredCard(null)}
          >
            <div className="stat-icon">{stat.icon}</div>
            <div className="stat-value">{stat.value}</div>
            <div className="stat-label">{stat.label}</div>
          </div>
        ))}
      </section>

      {/* Game Modes */}
      <section className="modes">
        <h3 className="mode-title">CHẾ ĐỘ CHƠI</h3>
        <div className="mode-grid">
          {/* Mode 1: Private Room */}
          <div className="mode-card">
            <div className="mode-icon">👥</div>
            <h4 className="mode-title-text">Chơi Cùng Bạn</h4>
            <p className="mode-text">
              Ghép trận với bạn bè. Nhập mã phòng để chơi hoặc tạo phòng mới cho bạn bè tham gia.
            </p>
            <input
              type="text"
              placeholder="Nhập mã phòng"
              value={roomId}
              onChange={(e) => setRoomId(e.target.value.trim())}
              className="mode-input"
            />
            <button
              className="mode-btn mode-btn-primary"
              onClick={() => roomId && onEnterRoom(roomId)}
              disabled={!roomId}
            >
              Vào phòng
            </button>
          </div>

          {/* Mode 2: Random Match */}
          <div className="mode-card">
            <div className="mode-icon">⚡</div>
            <h4 className="mode-title-text">Ghép Trận Nhanh</h4>
            <p className="mode-text">Tìm đối thủ ngẫu nhiên có cùng trình độ.</p>
            <button
              className="mode-btn mode-btn-primary"
              onClick={() => onEnterRoom("auto")}
            >
              Tìm Ngay
            </button>
          </div>

          {/* Mode 3: Stats */}
          <div className="mode-card">
            <div className="mode-icon">📊</div>
            <h4 className="mode-title-text">Thống Kê</h4>
            <p className="mode-text">Xem thành tích và lịch sử đấu của bạn.</p>
            <button className="mode-btn mode-btn-green">Xem Chi Tiết</button>
          </div>
        </div>
      </section>

      {/* ⭐ Sidebar - Truyền globalWS */}
      {showSidebar && (
        <Sidebar 
          user={user} 
          onClose={() => setShowSidebar(false)}
          globalWS={globalWS} 
        />
      )}

      {/* Footer */}
      <footer className="footer">
        <button className="logout-btn" onClick={onLogout}>
          Đăng Xuất
        </button>
      </footer>
    </div>
  );
}