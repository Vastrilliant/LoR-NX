// One launcher setting as a row (a menu, a slider with its percentage, a toggle), shared by the iOS launcher (Launcher.swift) and the Mac app's settings window (dm/mac/Launcher.swift).
// A row whose setting is fixed by an env file or by the launch environment is shown but disabled.
import SwiftUI

extension LauncherModel {
    func binding(_ s: Setting) -> Binding<String> { Binding(get: { self.values[s.env] ?? s.def }, set: { self.values[s.env] = $0 }) }
}

struct SettingRow: View {
    let s: Setting
    @ObservedObject var m: LauncherModel

    private var locked: Bool { m.fixed.contains(s.env) }
    private var note: String {
        let text = s.noteText(m.values[s.env] ?? s.def)   // a choice can have a line for each value (Pointer Mode)
        var parts = text.isEmpty ? [] : [text]
        if locked { parts.append(m.fromLaunch.contains(s.env) ? "Set at launch" : "Set by an env file") }
        if let by = m.forcedBy(s) { parts.append("On while \(by) is on") }
        return parts.joined(separator: " · ")
    }
    private var rangeValue: Binding<Double> {
        Binding(get: { Double(m.values[s.env] ?? s.def) ?? s.max ?? 1 },
                set: { m.values[s.env] = String(format: "%.2f", $0) })
    }
    private var percentage: String { m.rangeLabel(s, rangeValue.wrappedValue) }

    private var settingLabel: some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(s.label)
            if !note.isEmpty { Text(LocalizedStringKey(note)).font(.footnote).foregroundStyle(.secondary) }
        }
    }

    var body: some View {
        Group {
            switch s.kind {
            case "choice" where s.style == "segmented":
                VStack(alignment: .leading, spacing: 8) {
                    settingLabel
                    Picker(s.label, selection: m.binding(s)) {
                        ForEach(s.options ?? [], id: \.[0]) { Text($0[1]).tag($0[0]) }
                    }
                    .pickerStyle(.segmented)
                    .labelsHidden()
                }
            case "choice":
                Picker(selection: m.binding(s)) {
                    ForEach(s.options ?? [], id: \.[0]) { Text($0[1]).tag($0[0]) }
                } label: {
                    settingLabel
                }
                .pickerStyle(.menu)
            case "range":
                VStack(alignment: .leading, spacing: 8) {
                    HStack {
                        settingLabel
                        Spacer()
                        Text(percentage).monospacedDigit().foregroundStyle(.secondary)
                    }
                    Slider(value: rangeValue, in: (s.min ?? 0)...(s.max ?? 1), step: s.step ?? 0.05)
                        .accessibilityLabel(s.label)
                        .accessibilityValue(percentage)
                }
            default:
                Toggle(isOn: Binding(get: { (m.values[s.env] ?? s.def) == s.onValue }, set: { m.values[s.env] = $0 ? s.onValue : s.offValue })) {
                    settingLabel
                }
            }
        }
        .disabled(locked || m.greyedOut(s))
    }
}

#if os(iOS)   // the iPhone launcher only: the Mac window lists a mod's settings under it
// A mod's badge after its name ([EXPERIMENTAL]): orange when the launcher row names "tag_color": "orange", secondary otherwise.
struct ModTag: View {
    let s: Setting

    var body: some View {
        if let tag = s.tag {
            Text("[\(tag)]")
                .font(.caption.weight(.semibold))
                .foregroundStyle(s.tagColor == "orange" ? AnyShapeStyle(Color.orange) : AnyShapeStyle(.secondary))
        }
    }
}

// A mod's info panel (mod.json launcher "info" / "warning"): Menlo lines on the settings' grey, the warning in red.
// Shown at the top of a mod's settings page, or under its row when it has no settings of its own.
struct ModInfoPanel: View {
    let s: Setting

    var body: some View {
        if s.info != nil || s.warning != nil {
            VStack(alignment: .leading, spacing: 8) {
                ForEach(Array((s.info ?? "").components(separatedBy: "\n").filter { !$0.isEmpty }.enumerated()), id: \.offset) { item in
                    Text(item.element).fixedSize(horizontal: false, vertical: true)
                }
                if let warning = s.warning {
                    Text(warning).foregroundStyle(.red).fixedSize(horizontal: false, vertical: true)
                }
            }
            .font(.custom("Menlo", size: 15))
            .frame(maxWidth: .infinity, alignment: .leading)
            .padding(.vertical, 6)
        }
    }
}

// A mod with settings of its own, on the mods page: its switch, and a chevron that opens its settings page (ModSettingsPage). Tapping the switch only turns the mod on or off;
// tapping anywhere else on the row (the chevron included) opens the page. A tap gesture, not a Button: the mod's note holds a link to the original mod, which must still open.
// The chevron is drawn in the row's trailing inset, outside the layout, so the switch stays where the switches of the rows without settings are
struct ModEntryRow: View {
    let s: Setting
    @ObservedObject var m: LauncherModel
    let open: () -> Void

    private static let chevronWidth: CGFloat = 8, chevronGap: CGFloat = 13
    private var isOn: Bool { (m.values[s.env] ?? s.def) == s.onValue }
    private var locked: Bool { m.fixed.contains(s.env) }
    private var note: String {
        var parts = s.note.isEmpty ? [] : [s.note]
        if locked { parts.append(m.fromLaunch.contains(s.env) ? "Set at launch" : "Set by an env file") }
        if let by = m.forcedBy(s) { parts.append("On while \(by) is on") }
        return parts.joined(separator: " · ")
    }

    var body: some View {
        HStack(spacing: 12) {
            VStack(alignment: .leading, spacing: 4) {
                HStack(spacing: 6) {
                    Text(s.label)
                    ModTag(s: s)
                }
                if !note.isEmpty { Text(LocalizedStringKey(note)).font(.footnote).foregroundStyle(.secondary) }
            }
            .frame(maxWidth: .infinity, alignment: .leading)
            .contentShape(Rectangle())
            .onTapGesture(perform: open)
            Toggle(s.label, isOn: Binding(get: { isOn }, set: { m.values[s.env] = $0 ? s.onValue : s.offValue }))
                .labelsHidden()
                .disabled(locked || m.greyedOut(s))
        }
        .overlay(alignment: .trailing) {
            Image(systemName: "chevron.right").font(.footnote.weight(.semibold)).foregroundStyle(isOn ? AnyShapeStyle(Color.green) : AnyShapeStyle(.tertiary))
                .frame(width: Self.chevronWidth, height: 44)
                .contentShape(Rectangle())
                .onTapGesture(perform: open)
                .offset(x: Self.chevronWidth + Self.chevronGap)
        }
        .accessibilityElement(children: .contain)
        .accessibilityAction(named: "Open settings", open)
    }
}

// The mods page, pushed from the Mods section's Browse mods button: every mod in its group (LauncherModel.modCategories), a group with no mods says so. A mod with settings of its own opens them
// through open (the launcher's navigation path), as it did from the list
struct ModsBrowserPage: View {
    @ObservedObject var m: LauncherModel
    let open: (String) -> Void

    var body: some View {
        List {
            ForEach(LauncherModel.modCategories, id: \.self) { category in
                let mods = m.mods(in: category)
                Section(category) {
                    if mods.isEmpty {
                        Text("No mods yet").foregroundStyle(.secondary)
                    } else {
                        ForEach(mods) { s in
                            // a mod with settings, or with an info panel, opens a page; the rest are a switch
                            if m.modSettings(of: s).isEmpty && s.info == nil && s.warning == nil { SettingRow(s: s, m: m) }
                            else { ModEntryRow(s: s, m: m) { open(s.env) } }
                        }
                    }
                }
            }
        }
        .listStyle(.insetGrouped)
        .contentMargins(.horizontal, 12, for: .scrollContent)
        .navigationTitle("Mods")
        .navigationBarTitleDisplayMode(.inline)
    }
}

// The page of one mod's settings, pushed from its row; the navigation bar's back button returns to the list. The settings can be changed while the mod is off (they apply once it is on)
// A mod with an info panel (mod.json launcher "info" / "warning") shows it as the first row of the section, in Menlo, on the settings' own grey.
struct ModSettingsPage: View {
    let mod: Setting
    @ObservedObject var m: LauncherModel

    private var on: Bool { (m.values[mod.env] ?? mod.def) == mod.onValue }

    var body: some View {
        List {
            if mod.info != nil || mod.warning != nil {
                Section { ModInfoPanel(s: mod) }   // its own section, above the settings, so it stands apart
            }
            if !m.modSettings(of: mod).isEmpty {
                Section {
                    ForEach(m.modSettings(of: mod)) { SettingRow(s: $0, m: m) }
                } footer: {
                    if !on { Text("\(mod.label) is off. These settings apply once you turn it on.") }
                }
            }
        }
        .listStyle(.insetGrouped)
        .contentMargins(.horizontal, 12, for: .scrollContent)
        .navigationTitle(mod.label)
        .navigationBarTitleDisplayMode(.inline)
    }
}
#endif
