module ysyx_24090013_top (
    input clk,
    input rst,
    input  [31:0] imem_rdata,
    output        imem_ren,
    output [31:0] imem_addr
`ifdef SYNTHESIS
    ,
    output [31:0] synth_pc,
    output [31:0] synth_inst
`endif

);

`ifdef SYNTHESIS
  assign synth_pc   = imem_addr;
  assign synth_inst = imem_rdata;
`endif

  ysyx_24090013_openmips ysyx_24090013_openmips0 (
      .clk(clk),
      .rst(rst),

      .instrom_openmips_data(imem_rdata),
      .openmips_instrom_addr(imem_addr),
      .openmips_instrom_ren (imem_ren)
  );


endmodule
