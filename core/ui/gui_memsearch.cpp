/*
	Memory search screen for Flycast.

	This file is part of Flycast and is distributed under the terms of the
	GNU General Public License version 2 or later.
*/
#include "gui.h"
#include "imgui.h"
#include "gui_util.h"
#include "cheats.h"
#include "memsearch.h"
#include "hw/sh4/sh4_mem.h"

#include <cstdio>
#include <cstring>

static std::string formatValue(u32 v)
{
	char s[32];
	if (memorySearch.type() == MemorySearch::ValueType::Float)
	{
		float f;
		memcpy(&f, &v, sizeof(f));
		snprintf(s, sizeof(s), "%g", f);
	}
	else
		snprintf(s, sizeof(s), "%u", v);
	return s;
}

// Drawn inside the cheats window. Emulation is paused while it is shown.
void gui_memorySearch()
{
	static int typeIndex = 2;
	static char valueText[32];
	static const char *message = "";
	static const char * const typeNames[] = { "8-bit", "16-bit", "32-bit", "Float" };

	const u8 *ram = &mem_b[0];
	const u32 ramSize = RAM_SIZE;

	if (!memorySearch.active())
	{
		ImGui::TextWrapped("Pilih tipe data, isi nilai yang terlihat di game, lalu tekan Cari. "
				"Jika nilainya tidak diketahui (misalnya bar darah), tekan Nilai tidak diketahui.");
		for (int i = 0; i < 4; i++)
		{
			if (i != 0)
				ImGui::SameLine();
			ImGui::RadioButton(typeNames[i], &typeIndex, i);
		}
	}
	else
		ImGui::Text("Tipe: %s   Hasil: %zu", typeNames[(int)memorySearch.type()], memorySearch.count());

	InputText("Nilai", valueText, sizeof(valueText));

	const MemorySearch::ValueType type = memorySearch.active() ? memorySearch.type()
			: (MemorySearch::ValueType)typeIndex;
	u32 value = 0;
	const bool valid = MemorySearch::parse(valueText, type, value);

	if (!memorySearch.active())
	{
		if (ImGui::Button("Cari"))
		{
			if (valid) {
				memorySearch.start(ram, ramSize, type, &value);
				message = "";
			}
			else
				message = "Nilai tidak valid";
		}
		ImGui::SameLine();
		if (ImGui::Button("Nilai tidak diketahui"))
		{
			memorySearch.start(ram, ramSize, type, nullptr);
			message = "";
		}
	}
	else
	{
		if (ImGui::Button("Sama dengan nilai"))
		{
			if (valid) {
				memorySearch.refine(ram, ramSize, MemorySearch::Filter::Equal, value);
				message = "";
			}
			else
				message = "Nilai tidak valid";
		}
		ImGui::SameLine();
		if (ImGui::Button("Berubah"))
			memorySearch.refine(ram, ramSize, MemorySearch::Filter::Changed);
		ImGui::SameLine();
		if (ImGui::Button("Tetap"))
			memorySearch.refine(ram, ramSize, MemorySearch::Filter::Unchanged);
		if (ImGui::Button("Naik"))
			memorySearch.refine(ram, ramSize, MemorySearch::Filter::Increased);
		ImGui::SameLine();
		if (ImGui::Button("Turun"))
			memorySearch.refine(ram, ramSize, MemorySearch::Filter::Decreased);
		ImGui::SameLine();
		if (ImGui::Button("Ulang dari awal"))
		{
			memorySearch.reset();
			message = "";
		}
	}
	if (*message != '\0')
		ImGui::TextWrapped("%s", message);

	if (!memorySearch.active())
		return;

	constexpr size_t MaxShown = 100;
	if (memorySearch.count() > MaxShown)
		ImGui::TextWrapped("Menampilkan %d alamat pertama. Kembali ke game, ubah nilainya, lalu saring lagi.", (int)MaxShown);
	ImGui::Separator();
	for (u32 address : memorySearch.results(MaxShown))
	{
		ImguiID _(("addr" + std::to_string(address)).c_str());
		ImGui::AlignTextToFramePadding();
		ImGui::Text("%06X = %s", address, formatValue(memorySearch.read(ram, address)).c_str());
		ImGui::SameLine();
		const bool write = ImGui::Button("Ubah");
		ImGui::SameLine();
		const bool freeze = ImGui::Button("Kunci");
		if (!write && !freeze)
			continue;
		if (!valid)
		{
			message = "Isi kolom Nilai dengan nilai baru terlebih dahulu";
			continue;
		}
		try {
			if (write) {
				cheatManager.writeValue(address, value, memorySearch.bits());
				message = "Nilai diubah";
			}
			else {
				char name[48];
				snprintf(name, sizeof(name), "Kunci %06X = %s", address, formatValue(value).c_str());
				cheatManager.addFreezeCheat(name, address, value, memorySearch.bits());
				message = "Nilai dikunci. Matikan lewat daftar cheat.";
			}
		} catch (const FlycastException& e) {
			gui_error(e.what());
		}
	}
}
