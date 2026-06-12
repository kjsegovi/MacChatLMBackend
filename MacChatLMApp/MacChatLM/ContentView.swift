import Foundation
import SwiftUI

struct ContentView: View {

    @State private var viewModel = AppViewModel()

    var body: some View {
        ZStack{
            NavigationSplitView {
                SidebarView(viewModel: viewModel)
            } detail: {
                MainChatView(viewModel: viewModel)
            }
        }
        .toolbar {
            ToolbarItem(placement: .primaryAction) {
                Button {
                    viewModel.createNewChat()
                } label: {
                    Image(systemName: "square.and.pencil")
                }
            }
        }
    }

}

#Preview {
    ContentView()
}

