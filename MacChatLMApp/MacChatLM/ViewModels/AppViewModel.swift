import Foundation
import Observation

@Observable
final class AppViewModel {
    var chats: [Chat] = []
    var selectedChatID: UUID? 
    
    init() {
        let first = Chat(title: "Welcome")
        chats = [first]
        selectedChatID = first.id
    }

    var selectedChat: Chat? {
        chats.first { $0.id == selectedChatID }
    }

    func selectChat(id: UUID) {
        selectedChatID = id
    }

    func createNewChat() {
        let chat = Chat()
        chats.insert(chat, at: 0)
        selectedChatID = chat.id
    }

    func sendMessage(text: String) {
        let trimmed = text.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !trimmed.isEmpty,
            let index = chats.firstIndex(where: { $0.id == selectedChatID })
        else { return }

        chats[index].messages.append(Message(role: .user, text: trimmed))
        chats[index].messages.append(Message(role: .assistant, text: "Echo \(trimmed)"))
    }
}
