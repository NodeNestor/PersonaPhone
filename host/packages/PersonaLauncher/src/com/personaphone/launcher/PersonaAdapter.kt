package com.personaphone.launcher

import android.view.LayoutInflater
import android.view.View
import android.view.ViewGroup
import android.widget.ImageView
import android.widget.TextView
import androidx.recyclerview.widget.RecyclerView
import com.personaphone.PersonaStatus

class PersonaAdapter(
    private val onTap: (Int) -> Unit,
    private val onLongPress: (Int) -> Unit,
) : RecyclerView.Adapter<PersonaAdapter.VH>() {

    private val items = mutableListOf<PersonaStatus>()

    fun replace(list: List<PersonaStatus>) {
        items.clear(); items.addAll(list); notifyDataSetChanged()
    }

    fun update(status: PersonaStatus) {
        val idx = items.indexOfFirst { it.personaId == status.personaId }
        if (idx >= 0) { items[idx] = status; notifyItemChanged(idx) }
        else { items.add(status); notifyItemInserted(items.size - 1) }
    }

    fun markSwitching(id: Int) {
        val idx = items.indexOfFirst { it.personaId == id }
        if (idx >= 0) notifyItemChanged(idx, "switching")
    }
    fun markActive(id: Int) {
        items.forEachIndexed { i, s ->
            if (s.personaId == id && !s.isForeground) {
                items[i] = s.also { it.isForeground = true }
                notifyItemChanged(i)
            } else if (s.personaId != id && s.isForeground) {
                items[i] = s.also { it.isForeground = false }
                notifyItemChanged(i)
            }
        }
    }

    override fun onCreateViewHolder(parent: ViewGroup, viewType: Int): VH {
        val v = LayoutInflater.from(parent.context)
            .inflate(R.layout.item_persona, parent, false)
        return VH(v)
    }

    override fun onBindViewHolder(h: VH, p: Int) {
        val s = items[p]
        h.name.text = s.name
        h.state.text = s.state + (if (s.isForeground) " ●" else "")
        h.itemView.setOnClickListener { onTap(s.personaId) }
        h.itemView.setOnLongClickListener { onLongPress(s.personaId); true }
    }

    override fun getItemCount() = items.size

    class VH(v: View) : RecyclerView.ViewHolder(v) {
        val name: TextView = v.findViewById(R.id.persona_name)
        val state: TextView = v.findViewById(R.id.persona_state)
        val icon: ImageView = v.findViewById(R.id.persona_icon)
    }
}
