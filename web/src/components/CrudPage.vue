<script setup>
import { isAdmin } from '../auth'
import {
  ElAlert, ElButton, ElCard, ElDialog, ElForm, ElFormItem, ElInput, ElOption, ElSelect, ElTable,
  ElTableColumn, ElMessage, ElMessageBox
} from 'element-plus'
// 通用资料管理页：列表 + 关键词搜索 + 新增/编辑弹窗 + 删除
import { ref, reactive, computed, onMounted } from 'vue'
import { useRoute } from 'vue-router'
import { useData } from '../useData'
import { api, yuan } from '../api'

const props = defineProps({
  title: { type: String, required: true },
  resource: { type: String, required: true }, // 例如 'courses'，对应 /api/courses
  keyField: { type: String, required: true },
  columns: { type: Array, required: true }, // [{ prop, label, width, money, suffix }]
  fields: { type: Array, required: true }, // [{ prop, label, key, required, options, money, append, hint, addOnly }]
  searchPlaceholder: { type: String, default: '输入关键词搜索' },
  actionWidth: { type: Number, default: 140 }
})

const keyword = ref('')

const dialog = reactive({ visible: false, editing: null, form: {}, saving: false })

const { data: rows, loading, load, error } = useData(
  () => api.get('/' + props.resource, { q: keyword.value }), []
)

const editing = computed(() => dialog.editing !== null)
const visibleFields = computed(() => props.fields.filter((f) => !(editing.value && f.addOnly)))

function openAdd() {
  dialog.editing = null
  dialog.form = Object.fromEntries(props.fields.map((f) => [f.prop, f.default ?? '']))
  dialog.visible = true
}

function openEdit(row) {
  dialog.editing = row[props.keyField]
  dialog.form = Object.fromEntries(props.fields.filter((f) => !f.addOnly).map((f) => [f.prop, row[f.prop] ?? '']))
  dialog.visible = true
}

async function save() {
  if (dialog.saving) return
  for (const field of visibleFields.value) {
    const value = String(dialog.form[field.prop] ?? '').trim()
    if (!editing.value && field.required && !value) return ElMessage.warning('请填写' + field.label)
    if (field.key && value.includes('/')) return ElMessage.warning('编号不能包含斜杠')
  }
  dialog.saving = true
  try {
    const payload = Object.fromEntries(Object.entries(dialog.form)
      .filter(([, v]) => !editing.value || String(v ?? "").trim())
      .map(([k, v]) => [k, v === null ? '' : String(v)]))
    if (editing.value) {
      await api.put(`/${props.resource}/${encodeURIComponent(dialog.editing)}`, payload)
      ElMessage.success('保存成功')
    } else {
      const result = await api.post(`/${props.resource}`, payload)
      ElMessage.success(result.memberId ? `注册成功，卡号 ${result.memberId}` : '新增成功')
    }
    dialog.visible = false
    await load()
  } catch (e) {
    ElMessage.error(e.message)
  } finally {
    dialog.saving = false
  }
}

async function remove(row) {
  const key = row[props.keyField]
  try {
    await ElMessageBox.confirm(`确认删除${props.title}「${row.name ?? key}」（${key}）？`, '删除确认', {
      type: 'warning',
      confirmButtonText: '删除',
      cancelButtonText: '取消'
    })
  } catch {
    return
  }
  try {
    await api.del(`/${props.resource}/${encodeURIComponent(key)}`)
    ElMessage.success('删除成功')
    await load()
  } catch (e) {
    ElMessage.error(e.message)
  }
}

const route = useRoute()
onMounted(() => {
  if (isAdmin.value && route.query.action === 'add') openAdd()
})
</script>

<template>
  <el-card shadow="never">
    <template #header>
      <div class="toolbar">
        <span class="card-title">{{ title }}列表（{{ rows.length }}）</span>
        <div class="toolbar-actions">
          <el-input v-model="keyword" :placeholder="searchPlaceholder" clearable prefix-icon="Search"
                    style="width: 260px" @keyup.enter="load" @clear="load" />
          <el-button icon="Search" @click="load">搜索</el-button>
          <el-button v-if="isAdmin" type="primary" icon="Plus" @click="openAdd">新增{{ title }}</el-button>
        </div>
      </div>
    </template>

    <el-alert v-if="error" type="error" :title="error" />
    <el-table :data="rows" v-loading="loading" stripe border empty-text="暂无记录">
      <el-table-column v-for="c in columns" :key="c.prop" :prop="c.prop" :label="c.label" :width="c.width"
                       :min-width="c.minWidth ?? 100">
        <template #default="{ row }">
          <span v-if="c.money">{{ yuan(row[c.prop]) }}</span>
          <span v-else-if="row[c.prop] == null || row[c.prop] === ''">—</span>
          <span v-else>{{ row[c.prop] }}{{ c.suffix ?? '' }}</span>
        </template>
      </el-table-column>
      <el-table-column v-if="isAdmin" label="操作" :width="actionWidth" fixed="right">
        <template #default="{ row }">
          <slot name="actions" :row="row" />
          <el-button link type="primary" @click="openEdit(row)">编辑</el-button>
          <el-button link type="danger" @click="remove(row)">删除</el-button>
        </template>
      </el-table-column>
    </el-table>
  </el-card>

  <el-dialog v-if="isAdmin" v-model="dialog.visible" :title="(editing ? '编辑' : '新增') + title" width="500px" destroy-on-close>
    <el-alert v-if="editing" type="info" :closable="false" show-icon title="留空的字段将保留原值" style="margin-bottom: 16px" />
    <el-form label-width="120px" @submit.prevent="save">
      <el-form-item v-for="f in visibleFields" :key="f.prop" :label="f.label" :required="f.required && !editing">
        <el-select v-if="f.options" v-model="dialog.form[f.prop]" filterable :placeholder="f.placeholder ?? '请选择'"
                   class="full">
          <el-option v-for="o in f.options" :key="o.value" :label="o.label" :value="o.value" />
        </el-select>
        <el-input v-else v-model="dialog.form[f.prop]" :disabled="f.key && editing" :placeholder="f.placeholder">
          <template v-if="f.money" #append>元</template>
          <template v-else-if="f.append" #append>{{ f.append }}</template>
        </el-input>
        <div v-if="f.hint" class="hint">{{ f.hint }}</div>
      </el-form-item>
    </el-form>
    <template #footer>
      <el-button @click="dialog.visible = false">取消</el-button>
      <el-button type="primary" :loading="dialog.saving" @click="save">保存</el-button>
    </template>
  </el-dialog>
</template>
