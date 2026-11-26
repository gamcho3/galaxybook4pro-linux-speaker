// SPDX-License-Identifier: GPL-2.0
/*
 * max98390-smi-shim: stand-in for the drivers/acpi/scan.c part of
 * thesofproject/linux PR #5616, which is built into the kernel and cannot be
 * changed by a module.
 *
 * Without that change, ACPI enumerates the MAX98390 node as a single I2C
 * client ("i2c-MAX98390:00") instead of handing it to serial-multi-instantiate.
 * This module removes that client and registers a platform device bound to
 * the same ACPI node, so the patched serial-multi-instantiate driver can
 * create the 4 amplifier clients ("i2c-MAX98390:00-max98390-hda.N") exactly
 * as the upstream patch intends.
 */
#include <linux/acpi.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/platform_device.h>

static struct platform_device *shim_pdev;
static struct acpi_device *shim_adev;

static int __init max98390_smi_shim_init(void)
{
	struct platform_device_info info = {};
	struct i2c_client *client;

	shim_adev = acpi_dev_get_first_match_dev("MAX98390", NULL, -1);
	if (!shim_adev) {
		pr_info("max98390-smi-shim: no MAX98390 ACPI device, nothing to do\n");
		return -ENODEV;
	}

	client = i2c_find_device_by_fwnode(acpi_fwnode_handle(shim_adev));
	if (client) {
		pr_info("max98390-smi-shim: removing ACPI I2C client %s\n",
			dev_name(&client->dev));
		i2c_unregister_device(client);
		put_device(&client->dev);
	}

	info.name = acpi_dev_name(shim_adev);	/* "MAX98390:00" */
	info.id = PLATFORM_DEVID_NONE;
	info.fwnode = acpi_fwnode_handle(shim_adev);

	shim_pdev = platform_device_register_full(&info);
	if (IS_ERR(shim_pdev)) {
		int ret = PTR_ERR(shim_pdev);

		pr_err("max98390-smi-shim: platform device failed: %d\n", ret);
		shim_pdev = NULL;
		acpi_dev_put(shim_adev);
		return ret;
	}

	pr_info("max98390-smi-shim: registered platform device %s\n",
		dev_name(&shim_pdev->dev));
	return 0;
}

static void __exit max98390_smi_shim_exit(void)
{
	platform_device_unregister(shim_pdev);
	acpi_dev_put(shim_adev);
}

module_init(max98390_smi_shim_init);
module_exit(max98390_smi_shim_exit);

MODULE_DESCRIPTION("Hand the MAX98390 ACPI node to serial-multi-instantiate (Galaxy Book4)");
MODULE_LICENSE("GPL");
MODULE_SOFTDEP("post: serial-multi-instantiate");
