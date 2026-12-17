<script setup>
import { isAdmin } from '../auth'
import CrudPage from '../components/CrudPage.vue'

const fields = [
  { prop: 'typeId', label: '类型编号', required: true, key: true, placeholder: '1–9999 的整数' },
  { prop: 'name', label: '类型名称', required: true },
  { prop: 'percent', label: '实付比例', required: true, default: 100, append: '%', suffix: '%',
    hint: '输入 1–100 的整数，例如 90 表示九折。' }
]
const columns = [...fields, { prop: 'memberCount', label: '会员人数' }]
</script>

<template>
  <CrudPage title="会员类型" resource="member-types" key-field="typeId" :columns="isAdmin ? columns : fields" :fields="fields"
            search-placeholder="类型编号 / 名称" />
</template>
