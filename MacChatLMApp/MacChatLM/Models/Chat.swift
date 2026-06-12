import Foundation

struct Chat: Identifiable, Equatable {
    let id: UUID
    let title: String
    var messages: [Message]

    init(id: UUID = UUID(), title: String = "New Chat", messages: [Message] = []) {
        self.id = id
        self.title = title
        self.messages = messages
    }
}
