// @category Dampfsauna
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.AddressSpace;
import ghidra.program.model.data.Pointer;
import ghidra.program.model.listing.Data;
public class DgPtrCheck extends GhidraScript {
    @Override public void run() throws Exception {
        AddressSpace im = currentProgram.getAddressFactory().getAddressSpace("INTMEM");
        Data d = currentProgram.getListing().getDataAt(im.getAddress(0x2c));
        println("Ptr_RtcCtl type      : " + d.getDataType().getName()
              + "  len=" + d.getLength()
              + "  value=" + d.getValue());
        if (d.getDataType() instanceof Pointer p)
            println("points into space    : " + (p.getDataType()==null ? "(untyped)" : p.getDataType().getName()));
        println("refs from this data  : " + currentProgram.getReferenceManager()
                 .getReferenceCountFrom(im.getAddress(0x2c)));
        for (var r : currentProgram.getReferenceManager().getReferencesFrom(im.getAddress(0x2c)))
            println("   -> " + r.getToAddress() + " (" + r.getReferenceType() + ")");
        println("default data space   : " + currentProgram.getAddressFactory().getDefaultAddressSpace().getName());
    }
}
