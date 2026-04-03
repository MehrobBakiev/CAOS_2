#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/version.h>
#include <linux/string.h>

static char secret[] = "MELTDOWN_SECRET_AAAA";

static void rotate_secret(void) {
	u8 rnd[4];
	int len = strlen(secret);
	int i;

	get_random_bytes(rnd, sizeof(rnd));
	for (i = 0; i < 4; ++i)
		secret[len - 4 + i] = 'A' + (rnd[i] % 26);
}

static int show_addr(struct seq_file *m, void *v) {
	volatile char dummy;
	int i;
	/* Touch every byte of the secret to warm it in cache */
	for (i = 0; i < sizeof(secret); i++)
		dummy = secret[i];

	seq_printf(m, "%px\n", secret);
	return 0;
}

static int show_str(struct seq_file *m, void *v) {
	seq_printf(m, "%s\n", secret);
	rotate_secret();
	return 0;
}

static int proc_open_addr(struct inode *inode, struct file *file) {
	return single_open(file, show_addr, NULL);
}

static int proc_open_str(struct inode *inode, struct file *file) {
	return single_open(file, show_str, NULL);
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)
static struct proc_ops addr_fops = {
	.proc_open = proc_open_addr,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};

static struct proc_ops str_fops = {
	.proc_open = proc_open_str,
	.proc_read = seq_read,
	.proc_lseek = seq_lseek,
	.proc_release = single_release,
};
#else
static struct file_operations addr_fops = {
	.owner = THIS_MODULE,
	.open = proc_open_addr,
	.release = single_release,
	.read = seq_read,
	.llseek = seq_lseek,
};

static struct file_operations str_fops = {
	.owner = THIS_MODULE,
	.open = proc_open_str,
	.release = single_release,
	.read = seq_read,
	.llseek = seq_lseek,
};
#endif

static int __init secret_init(void) {
	struct proc_dir_entry *entry;

	rotate_secret();

	entry = proc_create("caos_read_addr", 0444, NULL, &addr_fops);
	if (!entry)
		return -ENOMEM;

	entry = proc_create("caos_read_str", 0400, NULL, &str_fops);
	if (!entry) {
		remove_proc_entry("caos_read_addr", NULL);
		return -ENOMEM;
	}

	pr_info("secret_module: loaded, secret at %px\n", secret);
	return 0;
}

static void __exit secret_exit(void) {
	remove_proc_entry("caos_read_str", NULL);
	remove_proc_entry("caos_read_addr", NULL);
	pr_info("secret_module: unloaded\n");
}

module_init(secret_init);
module_exit(secret_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Exposes kernel address of a secret string for Meltdown demo");
