
const API = "/api/messages";

const form = document.getElementById("messageForm");
const input = document.getElementById("messageInput");
const list = document.getElementById("messageList");

async function loadMessages() {
    const response = await fetch(API);
    const messages = await response.json();

    list.replaceChildren();

    messages.forEach(message => {
        const card = document.createElement("div");
        card.className = "message";

        const text = document.createElement("span");
        text.textContent = message.text;

        const button = document.createElement("button");
        button.className = "delete";
        button.textContent = "Delete";

        button.onclick = () => deleteMessage(message.id);

        card.append(text, button);
        list.appendChild(card);
    });
}

form.addEventListener("submit", async (e) => {
    e.preventDefault();

    const text = input.value.trim();
    if (!text) return;

    await fetch(API, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({ text })
    });

    input.value = "";
    loadMessages();
});

async function deleteMessage(id) {
    await fetch(`${API}/${id}`, {
        method: "DELETE"
    });

    loadMessages();
}

loadMessages();
