import Foundation

struct Message: Identifiable, Equatable {
    let id: UUID
    let role: Role
    var text: String

    enum Role: String, Equatable {
        case user
        case assistant
    }

    init(id: UUID = UUID(), role: Role, text: String) { 
        self.id = id
        self.role = role
        self.text = text
    }
}