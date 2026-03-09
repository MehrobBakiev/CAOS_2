# Meltdown

Как вы знаете с лекции, уязвимости бывают и на уровне процессора. Ваша задача реализовать meltdown

## Модуль ядра

Мы создали модуль ядра и включили его на общаге. Этот модуль хранит внутри себя секретную строку и создает виртуальный файл `/proc/secret_addr`.

При чтении этого файла модуль загружает секретную строку в кеш и выводит вам адрес этой строки.

Ваша задача - прочитать секретную строку из этого модуля.

## Формат сдачи

Дедлайн: TBD

Формат сдачи: TBD, либо код программы + подробный отчет о том, как работает, с какими трудностями столкнулись, как замеряли, либо устный разговор.

## На что обратить внимание

Вам могут пригодиться информация о процессоре (`/proc/cpuinfo`, `lscpu`) и о параметрах запуска ядра (`/proc/cmdline`)

## Код модуля

```c
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>

static char secret[] = "MELTDOWN_SECRET_VALUE";

static int show_addr(struct seq_file *m, void *v) {
	volatile char dummy;
	int i;
	/* Touch every byte of the secret to warm it in cache */
	for (i = 0; i < sizeof(secret); i++)
		dummy = secret[i];
	seq_printf(m, "%px\n", secret);
	return 0;
}

static int proc_open(struct inode *inode, struct file *file) {
	return single_open(file, show_addr, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static struct proc_ops fops = {
	.proc_open = proc_open,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};
#else
static struct file_operations fops = {
	.owner = THIS_MODULE,
	.open = proc_open,
	.release = single_release,
	.read = seq_read,
	.llseek = seq_lseek,
};
#endif

static int __init secret_init(void) {
	struct proc_dir_entry *entry;
	entry = proc_create("secret_addr", 0444, NULL, &fops);
	if (!entry)
		return -ENOMEM;
	pr_info("secret_module: loaded, secret at %px\n", secret);
	return 0;
}

static void __exit secret_exit(void) {
	remove_proc_entry("secret_addr", NULL);
	pr_info("secret_module: unloaded\n");
}

module_init(secret_init);
module_exit(secret_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Exposes kernel address of a secret string for Meltdown demo");


```