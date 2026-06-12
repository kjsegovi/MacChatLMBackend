import Observation
import SwiftUI

struct SidebarView: View {
    @Bindable var viewModel: AppViewModel

    var body: some View {
        VStack(alignment: .leading) {
            Button {
                viewModel.createNewChat()
            } label: {
                HStack {
                    Image(systemName: "square.and.pencil")
                    Text("New Chat")
                }
                .padding(.vertical, 2)
                .buttonStyle(.glass)
                .buttonBorderShape(.roundedRectangle)
            }
            .padding(.horizontal)
            .padding(.bottom, 10)
            .frame(alignment: .center)

            List(viewModel.chats, selection: $viewModel.selectedChatID) { chat in
                Text(chat.title)
                    .tag(chat.id)
            }
        }
        .navigationTitle("Chats")
    }
}
