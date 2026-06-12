import Observation
import SwiftUI

struct MainChatView: View {
    @Bindable var viewModel: AppViewModel
    
    @State private var draft = ""
    
    var body: some View {
        VStack {
            if let chat = viewModel.selectedChat {
                ScrollView {
                    VStack(alignment: .leading, spacing: 8) {
                        ForEach(chat.messages) { message in
                            HStack {
                                if message.role == .user { Spacer() }
                                Text(message.text)
                                    .padding(8)
                                    .background(message.role == .user ? Color.blue.opacity(0.2) : nil)
                                    .cornerRadius(8)
                                if message.role == .assistant { Spacer() }
                            }
                        }
                    }
                    .padding()
                }

                HStack {
                    TextField("Message", text: $draft)
                        .textFieldStyle(.roundedBorder)
                        .onSubmit { send() }
                    Button("Send", action: send)
                }
                .padding()
            } else {
                Text("Select a chat")
            }
        }
    }
    
    private func send() {
        viewModel.sendMessage(text: draft)
        draft = ""
    }
}
