import SwiftUI
import Foundation

struct Message: Identifiable, Equatable {
    let id = UUID()
    let role: Role
    var content: String
    let timedate:  Date = Date()
}

enum Role: String, Equatable {
    case user
    case assistant
}

struct MessageBubble: View {
    let message: Message
    
    var body: some View {
        HStack {
            if message.role == .user { Spacer(minLength: 40) }
            Text(message.content)
                            .padding(.horizontal, 14)
                            .padding(.vertical, 10)
                            .background(bubbleColor)
                            .foregroundStyle(textColor)
                            .clipShape(RoundedRectangle(cornerRadius: 8))
                            .textSelection(.enabled)
            
            if message.role == .assistant { Spacer(minLength: 40) }
        }
    }
    
    private var bubbleColor: Color {
        message.role == .user ? .gray : .clear
        }
        
    private var textColor: Color {
        message.role == .user ? .white : .primary
    }
}

struct InputBar: View {
    @Binding var draft: String
    let isStreaming: Bool
    let onSend: () -> Void
    
    var body: some View {
        HStack (alignment: .bottom, spacing: 8) {
            TextField("Message", text: $draft, axis: .vertical)
                            .textFieldStyle(.roundedBorder)
                            .lineLimit(1...6)
                            .onSubmit(send)
            Button(action: send) {
                            Image(systemName: "arrow.up.circle.fill")
                                .font(.title2)
                        }
                        .buttonStyle(.plain)
                        .disabled(!canSend)
        }
        .padding(.horizontal, 12)
        .padding(.vertical, 8)
    }
    private var canSend: Bool {
            !draft.trimmingCharacters(in: .whitespacesAndNewlines).isEmpty && !isStreaming
        }
        
        private func send() {
            guard canSend else { return }
            onSend()
        }
}

struct ContentView: View {
    @State private var messages: [Message] = [
            Message(role: .assistant, content: "Hi! Ask me anything."),
            Message(role: .user, content: "What's the capital of Japan?"),
            Message(role: .assistant, content: "Tokyo."),
        ]
        @State private var draft: String = ""
        @State private var isStreaming: Bool = false
        
        var body: some View {
            VStack(spacing: 0) {
                messageList
                Divider()
                InputBar(
                    draft: $draft,
                    isStreaming: isStreaming,
                    onSend: handleSend
                )
            }
        }
        
        private var messageList: some View {
            ScrollViewReader { proxy in
                ScrollView {
                    LazyVStack(spacing: 12) {
                        ForEach(messages) { message in
                            MessageBubble(message: message)
                                .id(message.id)
                        }
                    }
                    .padding()
                }
                .onChange(of: messages.last?.content) {
                    scrollToBottom(proxy: proxy)
                }
                .onChange(of: messages.count) {
                    scrollToBottom(proxy: proxy)
                }
            }
        }
        
        private func handleSend() {
            let text = draft.trimmingCharacters(in: .whitespacesAndNewlines)
            guard !text.isEmpty else { return }
            
            messages.append(Message(role: .user, content: text))
            draft = ""
            
            // Simulate a streamed assistant reply
            Task { await mockStreamReply(to: text) }
        }
        
        private func scrollToBottom(proxy: ScrollViewProxy) {
            guard let lastID = messages.last?.id else { return }
            withAnimation(.easeOut(duration: 0.2)) {
                proxy.scrollTo(lastID, anchor: .bottom)
            }
        }
        
        @MainActor
        private func mockStreamReply(to prompt: String) async {
            isStreaming = true
            defer { isStreaming = false }
            
            let reply = "You said: \(prompt). This is a mock streamed response, one word at a time."
            messages.append(Message(role: .assistant, content: ""))
            let lastIndex = messages.count - 1
            
            for word in reply.split(separator: " ") {
                try? await Task.sleep(for: .milliseconds(80))
                messages[lastIndex].content += (messages[lastIndex].content.isEmpty ? "" : " ") + word
            }
        }
}

#Preview {
    ContentView()
}
