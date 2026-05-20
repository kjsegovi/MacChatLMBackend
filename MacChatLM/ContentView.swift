//
//  ContentView.swift
//  MacChatLM
//
//  Created by Kevin Segovia on 5/18/26.
//

import SwiftUI

struct BasicVStack: Layout {
    func sizeThatFits(
        proposal: ProposedViewSize,
        subviews: Subviews,
        cache: inout()
    ) -> CGSize {
        
    }
    
    func placeSubviews(
        in bounds: CGRect,
        proposal: ProposedViewSize,
        subviews: Subviews,
        cache: inout ()
    ) {
        <#code#>
    }
}

struct ContentView: View {
    var body: some View {
        HStack{
            Text("side information here")
            VStack {
                Image(systemName: "globe")
                    .imageScale(.large)
                    .foregroundStyle(.tint)
                Text("Hello, world!")
            }
            .padding()
        }
    }
}

#Preview {
    ContentView()
}
