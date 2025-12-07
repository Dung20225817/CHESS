function makeWsUrl(): string {
    const proto = window.location.protocol === "https:" ? "wss:" : "ws:";
    const envHost = process.env.REACT_APP_WS_HOST;
    const host = envHost || `${window.location.hostname}:8765`;
    return `${proto}//${host}`;
}

export function getFriendsWS(user_id: string, timeoutMs = 10000): Promise<string[]> {
    return new Promise((resolve) => {
        console.log("🔄 Requesting friend list for user:", user_id);

        const url = makeWsUrl();
        let settled = false;
        const ws = new WebSocket(url);

        const cleanup = () => {
            try { ws.close(); } catch { }
            ws.onopen = ws.onmessage = ws.onerror = ws.onclose = null;
        };

        const finish = (ok: boolean, friends: string[] = []) => {
            if (settled) return;
            settled = true;
            console.log(ok ? "✅ Friend list loaded" : "❌ Failed to load friend list");
            cleanup();
            resolve(friends);
        };

        const timer = window.setTimeout(() => {
            console.warn(`⏱️ GET_FRIENDS timeout after ${timeoutMs}ms`);
            finish(false, []);
        }, timeoutMs);

        ws.onopen = () => {
            console.log("🔌 WS connected for GET_FRIENDS");

            const msg = JSON.stringify({
                type: "GET_FRIENDS",
                user_id,
            });

            console.log("📤 Sending GET_FRIENDS request:", msg);
            ws.send(msg);
        };

        ws.onmessage = (ev) => {
            console.log("📥 Friend response received:", ev.data);

            try {
                const data =
                    typeof ev.data === "string" ? JSON.parse(ev.data) : ev.data;

                if (data.type === "GET_FRIENDS") {
                    clearTimeout(timer);

                    if (data.success === undefined || data.success === true) {
                        const friendNames = data.friends.map((f: any) => f.username);

                        console.log("📦 Friend list:", friendNames);
                        finish(true, friendNames);
                    } else {
                        finish(false, []);
                    }

                    return;
                }

                if (data.type === "error") {
                    clearTimeout(timer);
                    console.error("❌ Server error:", data.msg);
                    finish(false, []);
                    return;
                }

                console.warn("⚠️ Unexpected WS response type:", data.type);

            } catch (err) {
                console.error("💥 Failed to parse WS response:", err);
            }
        };

        ws.onerror = (ev) => {
            console.error("❌ WS error:", ev);
            clearTimeout(timer);
            finish(false, []);
        };

        ws.onclose = () => {
            console.log("🔌 WS closed for GET_FRIENDS");
            if (!settled) finish(false, []);
            clearTimeout(timer);
        };
    });
}

export function addFriendWS(
    user_id: string,
    friend_id: string,
    timeoutMs = 10000
): Promise<{ success: boolean; message?: string }> {
    return new Promise((resolve) => {
        console.log("➕ Adding friend:", { user_id, friend_id });

        const url = makeWsUrl();
        let settled = false;
        const ws = new WebSocket(url);

        const cleanup = () => {
            try { ws.close(); } catch { }
            ws.onopen = ws.onmessage = ws.onerror = ws.onclose = null;
        };

        const finish = (success: boolean, message?: string) => {
            if (settled) return;
            settled = true;
            console.log(success ? "✅ Friend added successfully" : "❌ Failed to add friend");
            cleanup();
            resolve({ success, message });
        };

        const timer = window.setTimeout(() => {
            console.warn(`⏱️ ADD_FRIEND timeout after ${timeoutMs}ms`);
            finish(false, "Request timeout");
        }, timeoutMs);

        ws.onopen = () => {
            console.log("🔌 WS connected for ADD_FRIEND");

            const msg = JSON.stringify({
                type: "ADD_FRIEND",
                user_id,
                friend_id,
            });

            console.log("📤 Sending ADD_FRIEND request:", msg);
            ws.send(msg);
        };

        ws.onmessage = (ev) => {
            console.log("📥 Add friend response received:", ev.data);

            try {
                const data =
                    typeof ev.data === "string" ? JSON.parse(ev.data) : ev.data;

                if (data.type === "ADD_FRIEND") {
                    clearTimeout(timer);

                    if (data.success) {
                        finish(true, data.message || "Friend added successfully");
                    } else {
                        finish(false, data.message || "Failed to add friend");
                    }

                    return;
                }

                if (data.type === "error") {
                    clearTimeout(timer);
                    console.error("❌ Server error:", data.msg);
                    finish(false, data.msg || "Server error");
                    return;
                }

                console.warn("⚠️ Unexpected WS response type:", data.type);

            } catch (err) {
                console.error("💥 Failed to parse WS response:", err);
                clearTimeout(timer);
                finish(false, "Failed to parse response");
            }
        };

        ws.onerror = (ev) => {
            console.error("❌ WS error:", ev);
            clearTimeout(timer);
            finish(false, "WebSocket connection error");
        };

        ws.onclose = () => {
            console.log("🔌 WS closed for ADD_FRIEND");
            if (!settled) finish(false, "Connection closed");
            clearTimeout(timer);
        };
    });
}

export function deleteFriendWS(
    user_id: string,
    friend_id: string,
    timeoutMs = 10000
): Promise<{ success: boolean; message?: string }> {
    return new Promise((resolve) => {
        console.log("🗑️ Deleting friend:", { user_id, friend_id });

        const url = makeWsUrl();
        let settled = false;
        const ws = new WebSocket(url);

        const cleanup = () => {
            try { ws.close(); } catch { }
            ws.onopen = ws.onmessage = ws.onerror = ws.onclose = null;
        };

        const finish = (success: boolean, message?: string) => {
            if (settled) return;
            settled = true;
            console.log(success ? "✅ Friend deleted successfully" : "❌ Failed to delete friend");
            cleanup();
            resolve({ success, message });
        };

        const timer = window.setTimeout(() => {
            console.warn(`⏱️ DELETE_FRIEND timeout after ${timeoutMs}ms`);
            finish(false, "Request timeout");
        }, timeoutMs);

        ws.onopen = () => {
            console.log("🔌 WS connected for DELETE_FRIEND");

            const msg = JSON.stringify({
                type: "DELETE_FRIEND",
                user_id,
                friend_id,
            });

            console.log("📤 Sending DELETE_FRIEND request:", msg);
            ws.send(msg);
        };

        ws.onmessage = (ev) => {
            console.log("📥 Delete friend response received:", ev.data);

            try {
                const data =
                    typeof ev.data === "string" ? JSON.parse(ev.data) : ev.data;

                if (data.type === "DELETE_FRIEND") {
                    clearTimeout(timer);

                    if (data.success) {
                        finish(true, data.message || "Friend deleted successfully");
                    } else {
                        finish(false, data.message || "Failed to delete friend");
                    }

                    return;
                }

                if (data.type === "error") {
                    clearTimeout(timer);
                    console.error("❌ Server error:", data.msg);
                    finish(false, data.msg || "Server error");
                    return;
                }

                console.warn("⚠️ Unexpected WS response type:", data.type);

            } catch (err) {
                console.error("💥 Failed to parse WS response:", err);
                clearTimeout(timer);
                finish(false, "Failed to parse response");
            }
        };

        ws.onerror = (ev) => {
            console.error("❌ WS error:", ev);
            clearTimeout(timer);
            finish(false, "WebSocket connection error");
        };

        ws.onclose = () => {
            console.log("🔌 WS closed for DELETE_FRIEND");
            if (!settled) finish(false, "Connection closed");
            clearTimeout(timer);
        };
    });
}